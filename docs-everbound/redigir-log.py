"""Redija logs locais antes de preparar uma cópia para compartilhamento."""

import argparse
import getpass
import ipaddress
import re
from pathlib import Path


SECRET_KEYS = (
    r"(?:authorization|proxy[-_]authorization|(?:access|refresh|session|auth)[-_]?token"
    r"|token|(?:[a-z_]*password)|passwd|pwd|(?:x[-_])?api[-_]?key|client[-_]?secret|secret)"
)
SECRET_FIELD = re.compile(
    rf"""(?ix)
    (?<![\w-])(?P<key>["']?{SECRET_KEYS}["']?\s*[:=]\s*)
    (?P<value>"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'
      |(?:Bearer|Basic)\s+[^\s,;|'"&]+|[^\s,;|'"&]+)
    """
)
AUTH_VALUE = re.compile(r"(?i)\b(?:Bearer|Basic)[ \t]+[A-Za-z0-9._~+/=-]+")
TOKEN_VALUE = re.compile(
    r"\b(?:eyJ[\w-]+\.[\w-]+\.[\w-]+|gh[pousr]_[A-Za-z0-9_]{12,}"
    r"|github_pat_[A-Za-z0-9_]{12,})\b"
)
PATH_START = r"(?:[A-Za-z]:[\\/]|\\\\|//(?=[^/\s]+/)|/(?:home|Users|mnt|media|tmp|private)/)"
QUOTED_PATH = re.compile(
    rf"""(?i)(?P<quote>["'])(?:{PATH_START})[^\r\n]*?(?P=quote)"""
)
BARE_PATH = re.compile(
    rf"""(?ix)
    (?<![\w:/]){PATH_START}
    (?:(?![ \t]+[\w.-]+[ \t]*[:=])[^\r\n"'<>|;,])*
    """
)
USER_FIELD = re.compile(
    r"""(?ix)(?<![\w-])(["']?(?:windows[-_]?user(?:name)?|username|logonuser|user)["']?\s*[:=]\s*)"""
    r"""("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[^\s,;|'"&]+)"""
)
IPV6_CANDIDATE = re.compile(
    r"(?<![\w:])(?:\[([0-9a-f:.]+(?:%[\w.-]+)?)\]"
    r"|([0-9a-f.]*:[0-9a-f:.]+(?:%[\w.-]+)?))(?!\w)",
    re.IGNORECASE,
)
IPV4_CANDIDATE = re.compile(r"(?<![\w.])(?:\d{1,3}\.){3}\d{1,3}(?!\w|\.\d)")


def redact_ip(match):
    candidate = match.group()
    text = next((group for group in match.groups() if group), candidate)
    address = text.rstrip(".")
    try:
        ipaddress.ip_address(address)
    except ValueError:
        return candidate
    return "[IP]" + text[len(address):]


def redact_field(match, replacement):
    key, value = match.groups()
    quote = value[0] if value[0] in ("'", '"') else ""
    return f"{key}{quote}{replacement}{quote}"


def redact(text, usernames=()):
    text = SECRET_FIELD.sub(lambda match: redact_field(match, "[SEGREDO]"), text)
    text = AUTH_VALUE.sub("[SEGREDO]", text)
    text = TOKEN_VALUE.sub("[SEGREDO]", text)
    text = QUOTED_PATH.sub(lambda match: f'{match["quote"]}[CAMINHO]{match["quote"]}', text)
    text = BARE_PATH.sub("[CAMINHO]", text)
    text = USER_FIELD.sub(lambda match: redact_field(match, "[USUARIO]"), text)
    for name in sorted(set(filter(None, usernames)), key=len, reverse=True):
        pattern = rf"(?<![\w-]){re.escape(name)}(?![\w-])"
        text = re.sub(pattern, "[USUARIO]", text, flags=re.IGNORECASE)
    text = IPV6_CANDIDATE.sub(redact_ip, text)
    return IPV4_CANDIDATE.sub(redact_ip, text)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("origem", type=Path)
    parser.add_argument("saida", type=Path, help="Arquivo novo em UTF-8")
    parser.add_argument("--user", action="append", default=[], help="Nome adicional a remover")
    args = parser.parse_args()
    try:
        raw = args.origem.read_bytes()
        encoding = "utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
        cleaned = redact(raw.decode(encoding), [getpass.getuser(), *args.user])
        with args.saida.open("x", encoding="utf-8", newline="") as output:
            output.write(cleaned)
    except (OSError, UnicodeError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
