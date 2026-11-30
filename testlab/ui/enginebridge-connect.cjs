"use strict";

const path = require("node:path");
const { pathToFileURL } = require("node:url");

function portNumber(value) {
    const port = Number(value);
    if (!Number.isInteger(port) || port < 1024 || port > 65535) {
        throw new Error("Expected a local port from 1024 to 65535");
    }
    return port;
}

async function evaluate(endpoint, expression) {
    return new Promise((resolve, reject) => {
        const ws = new WebSocket(endpoint);
        const timer = setTimeout(() => finish(new Error("CDP request timed out")), 5000);
        function finish(error, value) {
            clearTimeout(timer);
            ws.close();
            if (error) reject(error);
            else resolve(value);
        }
        ws.addEventListener("open", () => {
            ws.send(JSON.stringify({
                id: 1,
                method: "Runtime.evaluate",
                params: { expression, returnByValue: true }
            }));
        });
        ws.addEventListener("error", () => finish(new Error("Failed to open QA CDP endpoint")));
        ws.addEventListener("close", () => finish(new Error("CDP closed before responding")));
        ws.addEventListener("message", event => {
            const response = JSON.parse(event.data);
            if (response.id !== 1) return;
            if (response.error || response.result.exceptionDetails) {
                finish(new Error("The overlay did not accept the QA request"));
            } else {
                finish(null, response.result.result.value);
            }
        });
    });
}

async function main() {
    const [action, rawDebugPort, overlayFile, rawServerPort] = process.argv.slice(2);
    if (!["probe", "connect", "disconnect"].includes(action) || !overlayFile) {
        throw new Error("Usage: enginebridge-connect.cjs probe|connect|disconnect <CEF port> <staged UI/index.html> [server port]");
    }
    const debugPort = portNumber(rawDebugPort);
    const fileUrl = pathToFileURL(path.resolve(overlayFile)).href;
    const response = await fetch(`http://127.0.0.1:${debugPort}/json/list`, {
        signal: AbortSignal.timeout(5000)
    });
    if (!response.ok) throw new Error(`CEF returned HTTP ${response.status}`);
    const targets = (await response.json()).filter(target =>
        target.type === "page" && target.url.toLowerCase() === fileUrl.toLowerCase());
    if (targets.length !== 1) throw new Error("Expected exactly one staged Everbound overlay");
    const endpoint = new URL(targets[0].webSocketDebuggerUrl);
    if (endpoint.protocol !== "ws:" || endpoint.hostname !== "127.0.0.1" || endpoint.port !== String(debugPort)) {
        throw new Error("CEF target did not resolve to the selected loopback port");
    }

    let expression = 'typeof globalThis.skyrimtogether?.connect === "function"';
    if (action === "connect") {
        expression = `globalThis.skyrimtogether.connect("127.0.0.1", ${portNumber(rawServerPort)}, ""); true;`;
    } else if (action === "disconnect") {
        expression = "globalThis.skyrimtogether.disconnect(); true;";
    }
    if (!(await evaluate(endpoint, expression))) throw new Error("Everbound overlay bridge unavailable");
    console.log(`qa_overlay=${debugPort} action=${action} ok`);
}

main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
});
