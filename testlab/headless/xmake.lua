set_xmakever("3.0.0")
set_languages("c99", "cxx20")
add_rules("mode.releasedbg")

if is_plat("windows") then
    set_arch("x64")
    set_runtimes("MT")
    add_defines("NOMINMAX")
    add_cxflags("/bigobj")
end

add_requires(
    "tiltedcore 0.2.9",
    "hopscotch-map v2.3.1",
    "snappy 1.1.10",
    "gamenetworkingsockets v1.4.1",
    "libuv v1.48.0",
    "glm 0.9.9+8",
    "zlib v1.3.1"
)

add_requireconfs("*.mimalloc", { version = "2.2.4", override = true })
add_requireconfs("*.cmake", { version = "3.30.2", override = true })
add_requireconfs("*.openssl", { version = "1.1.1-w", override = true })
add_requireconfs("*.zlib", { version = "v1.3.1", override = true })
add_requireconfs("*.protobuf*", { version = "26.1", override = true })
add_requireconfs("**.abseil*", { version = "20250127.1", override = true })

local root = path.join(os.scriptdir(), "..", "..")

target("everbound_headless")
    set_kind("binary")
    add_files("main.cpp")
    add_defines("STEAMNETWORKINGSOCKETS_STATIC_LINK")
    add_includedirs(
        path.join(root, "Code", "encoding"),
        path.join(root, "Code"),
        path.join(root, "Libraries", "TiltedConnect", "Code", "connect", "include"),
        path.join(root, "build")
    )
    add_linkdirs(path.join(root, "build", "windows", "x64", "releasedbg"))
    add_links("SkyrimEncoding", "TiltedConnect")
    add_packages("tiltedcore", "hopscotch-map", "snappy", "gamenetworkingsockets", "libuv", "glm", "zlib")
    if is_plat("windows") then
        add_syslinks("ws2_32", "iphlpapi", "crypt32", "bcrypt", "userenv", "psapi", "advapi32")
    end
