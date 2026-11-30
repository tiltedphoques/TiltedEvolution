#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <REL/AddressLibraryV5.h>

// VersionDb's path overload takes a TiltedPhoques string; this experiment calls its numeric overload.
namespace TiltedPhoques
{
using String = std::string;
}
#include "VersionDb.h"

namespace
{
using Clock = std::chrono::steady_clock;
using Candidate = REL::detail::address_library_v5;
constexpr std::array<uint32_t, 4> kVersion{1, 7, 104, 0};
constexpr size_t kTrials = 9;

struct Comparison
{
    size_t MappedCount{};
    size_t IdCount{};
    std::array<double, kTrials> LegacyMs{};
    std::array<double, kTrials> CandidateMs{};
};

void Compare(const std::filesystem::path& acGame, const std::filesystem::path& acDatabase, bool aCandidateFirst,
             Comparison& aComparison, size_t aTrial)
{
    VersionDb legacy;
    std::vector<uint32_t> candidate;
    const auto loadLegacy = [&] {
        const auto start = Clock::now();
        if (!legacy.Load(acGame, kVersion[0], kVersion[1], kVersion[2], kVersion[3]))
            throw std::runtime_error("Legacy failed to load the Address Library.");
        aComparison.LegacyMs[aTrial] = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    };
    const auto loadCandidate = [&] {
        const auto start = Clock::now();
        binary_io::file_istream stream(acDatabase);
        const auto [format] = stream.read<uint32_t>();
        const auto header = Candidate::read_header(stream, format);
        if (header.version != kVersion || std::filesystem::file_size(acDatabase) != Candidate::expected_size(header.address_count))
            throw std::runtime_error("Candidate fixture version or size does not match.");
        candidate.resize(header.address_count);
        Candidate::read_entries(stream, header.address_count, [&](uint64_t aId, uint64_t aRva) {
            candidate[aId] = static_cast<uint32_t>(aRva);
        });
        aComparison.CandidateMs[aTrial] = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    };

    if (aCandidateFirst)
    {
        loadCandidate();
        loadLegacy();
    }
    else
    {
        loadLegacy();
        loadCandidate();
    }

    size_t mappedCount = 0;
    for (size_t id = 0; id < candidate.size(); ++id)
    {
        unsigned long long legacyRva = 0;
        const bool exists = legacy.FindOffsetById(id, legacyRva);
        if (exists != (candidate[id] != 0) || legacyRva != candidate[id])
            throw std::runtime_error("Mapping mismatch at ID " + std::to_string(id));
        mappedCount += exists;
    }

    if (mappedCount != legacy.GetOffsetMap().size())
        throw std::runtime_error("Legacy reported IDs outside the candidate table.");
    aComparison.MappedCount = mappedCount;
    aComparison.IdCount = candidate.size();
}

void VerifyV5Preflight(const std::filesystem::path& acFixtureRoot)
{
    const auto directory = acFixtureRoot / "Data" / "SKSE" / "Plugins";
    std::filesystem::create_directories(directory);
    const auto filename = directory / "versionlib-1-7-104-0.bin";

    struct Fixture
    {
        uint32_t Format{5};
        std::array<uint32_t, 4> Version{kVersion};
        char Module[64]{"SkyrimSE.exe"};
        uint32_t PointerSize{8};
        uint32_t DataFormat{0};
        uint32_t AddressCount{3};
        uint32_t Entries[3]{0, 0x1000, 0x2000};
    };
    static_assert(sizeof(Fixture) == 108);

    const Fixture valid{};
    const auto write = [&](const Fixture& acFixture, size_t aSize = sizeof(Fixture), bool aTrailingByte = false) {
        std::ofstream out(filename, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(&acFixture), static_cast<std::streamsize>(aSize));
        if (aTrailingByte)
            out.put(0);
        out.close();
        if (!out)
            throw std::runtime_error("Could not write QA fixture.");
    };
    const auto load = [&](VersionDb& aDatabase) {
        return aDatabase.Load(acFixtureRoot, kVersion[0], kVersion[1], kVersion[2], kVersion[3]);
    };

    VersionDb database;
    const auto verifyValid = [&] {
        write(valid);
        unsigned long long value{};
        if (!load(database) || database.GetOffsetMap().size() != 2 ||
            !database.FindOffsetById(1, value) || value != 0x1000 ||
            !database.FindIdByOffset(0x2000, value) || value != 2)
            throw std::runtime_error("Valid V5 fixture did not load as expected.");
    };

    unsigned int rejected = 0;
    const auto reject = [&](const char* apName, const Fixture& acFixture, size_t aSize = sizeof(Fixture),
                            bool aTrailingByte = false) {
        verifyValid();
        write(acFixture, aSize, aTrailingByte);
        unsigned long long id{};
        if (load(database) || !database.GetOffsetMap().empty() || database.FindIdByOffset(0x1000, id) ||
            !database.GetLoadedVersionString().empty() || !database.GetModuleName().empty())
            throw std::runtime_error(std::string("Invalid V5 fixture was not cleared: ") + apName);
        ++rejected;
    };

    reject("short prefix", valid, 2);
    reject("short header", valid, 91);
    reject("truncated entries", valid, sizeof(Fixture) - 1);
    reject("trailing byte", valid, sizeof(Fixture), true);

    auto fixture = valid;
    fixture.Version[2] = 99;
    reject("wrong runtime", fixture);
    fixture = valid;
    fixture.Module[0] = 'x';
    reject("wrong module", fixture);
    fixture = valid;
    std::fill(std::begin(fixture.Module), std::end(fixture.Module), 'x');
    reject("unterminated module", fixture);
    fixture = valid;
    fixture.PointerSize = 4;
    reject("wrong pointer width", fixture);
    fixture = valid;
    fixture.DataFormat = 1;
    reject("wrong data encoding", fixture);
    fixture = valid;
    fixture.AddressCount = UINT32_MAX;
    reject("inconsistent count", fixture);
    fixture = valid;
    std::fill(std::begin(fixture.Entries), std::end(fixture.Entries), 0);
    reject("no mapped entries", fixture);
    verifyValid();
    std::cout << "V5 rejected fixtures=" << rejected << " valid reload=pass\n";
}

double Median(std::array<double, kTrials> aValues)
{
    std::sort(aValues.begin(), aValues.end());
    return aValues[kTrials / 2];
}
}

int wmain(int argc, wchar_t** argv)
{
    if (argc != 2 && (argc != 3 || std::wstring_view(argv[1]) != L"--test-v5"))
    {
        std::cerr << "Usage: address_library_probe <Skyrim directory> | --test-v5 <QA fixture directory>\n";
        return 2;
    }

    try
    {
        if (argc == 3 && std::wstring_view(argv[1]) == L"--test-v5")
        {
            VerifyV5Preflight(argv[2]);
            return 0;
        }

        const std::filesystem::path game(argv[1]);
        const auto database = game / "Data" / "SKSE" / "Plugins" / "versionlib-1-7-104-0.bin";
        Comparison comparison;
        for (size_t trial = 0; trial < kTrials; ++trial)
            Compare(game, database, trial % 2 == 0, comparison, trial);

        std::cout << "trials=" << kTrials << " ids=" << comparison.IdCount << " nonzero=" << comparison.MappedCount
                  << " mismatches=0\n"
                  << "load_ms_legacy_median=" << Median(comparison.LegacyMs)
                  << " load_ms_candidate_dense_median=" << Median(comparison.CandidateMs) << '\n';
        return 0;
    }
    catch (const std::exception& acError)
    {
        std::cerr << acError.what() << '\n';
        return 1;
    }
}
