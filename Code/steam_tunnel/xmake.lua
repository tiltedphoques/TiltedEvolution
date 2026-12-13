
target("SteamTunnel")
    set_kind("binary")
    set_group("Server")

    add_includedirs(".")
    add_headerfiles("*.h")
    add_files("*.cpp")
    add_syslinks("ws2_32", "winmm", "advapi32", "user32")
