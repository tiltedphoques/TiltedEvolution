
local function build_client(name)
target(name)
    set_kind("static")
    set_group("Client")
    add_includedirs(".","../../Libraries/")
    set_pcxxheader("TiltedOnlinePCH.h")

    -- latest game version by default (see main.cpp in client)
    if is_config("skyrim_version", "1.6.1170") then
        add_defines("TP_SKYRIM_1_6_1170", {public = true})
    end

    -- exclude game specifc stuff
    add_headerfiles("**.h|Games/Skyrim/**")
    add_files("**.cpp|Games/Skyrim/**")

    after_install(function(target)
        -- copy dlls
        for _, pkg_with_dlls in ipairs({"cef", "discord"}) do
            local linkdir = target:pkg(pkg_with_dlls):get("linkdirs")
            local bindir = path.join(linkdir, "..", "bin")
            os.cp(bindir, target:installdir())
        end
        -- copy the built UI (pnpm --prefix Code/skyrim_ui deploy:production -> Code/skyrim_ui/dist/UI);
        -- the game loads <exe dir>\UI\index.html (TiltedUI OverlayApp.cpp). xmake does not build the UI,
        -- so only copy it when it exists and say so loudly when it does not.
        local builtui = path.join(target:scriptdir(), "..", "skyrim_ui", "dist", "UI")
        if os.isfile(path.join(builtui, "index.html")) then
            local uidest = path.join(target:installdir(), "bin", "UI")
            os.mkdir(uidest)
            os.cp(path.join(builtui, "*"), uidest)
        else
            cprint("${yellow}warning: ${clear}%s not found; run `pnpm --prefix Code/skyrim_ui install && pnpm --prefix Code/skyrim_ui deploy:production` before `xmake install` or the package will have no UI", builtui)
        end
        -- copy ui assets
        local uidir = path.join(target:scriptdir(), "..", "skyrim_ui", "src")
        os.cp(path.join(uidir, "assets", "images", "cursor.dds"), path.join(target:installdir(), "bin", "assets", "images", "cursor.dds"))
        os.cp(path.join(uidir, "assets", "images", "cursor.png"), path.join(target:installdir(), "bin", "assets", "images", "cursor.png"))
        os.rm(path.join(target:installdir(), "bin", "**Tests.exe"))
    end)

    add_files("Games/Skyrim/**.cpp")
    add_headerfiles("Games/Skyrim/**.h")
    -- rather hacky:
    add_includedirs("Games/Skyrim")
    add_deps("SkyrimEncoding")
    add_deps(
        "UiProcess",
        "CommonLib",
        "BaseLib",
        "ImGuiImpl",
        "TiltedConnect",
        "TiltedReverse",
        "TiltedHooks",
        "TiltedUi",
        {inherit = true}
    )

    add_packages(
        "tiltedcore",
        "spdlog",
        "hopscotch-map",
        "cryptopp",
        "gamenetworkingsockets",
        "discord",
        "imgui",
        "cef",
        "minhook",
        "entt",
        "glm",
        "mem",
        "xbyak")

    add_syslinks(
        "version",
        "dbghelp",
        "kernel32")
end

build_client("SkyrimTogetherClient")
