#include <catch2/catch.hpp>

#include <boost/filesystem/operations.hpp>
#include <filesystem>

#include "libslic3r/Format/ExternalMixedFilament.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/Model.hpp"
#include "libslic3r/Preset.hpp"
#include "libslic3r/miniz_extension.hpp"

using namespace Slic3r;

TEST_CASE("Optional third-party 3MF settings respect the import size limit", "[external_mixed_3mf]")
{
    struct TemporaryArchive {
        std::filesystem::path path = std::filesystem::temp_directory_path() / boost::filesystem::unique_path("mixed-%%%%-%%%%.3mf").string();
        mz_zip_archive reader{};
        mz_zip_archive writer{};
        PlateDataPtrs plates;
        std::vector<Preset*> presets;

        ~TemporaryArchive()
        {
            if (reader.m_pState) close_zip_reader(&reader);
            if (writer.m_pState) close_zip_writer(&writer);
            release_PlateData_list(plates);
            for (auto* preset : presets)
                delete preset;
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }
    } archive;

    const bool oversized = GENERATE(false, true);
    std::string settings = R"({"mixed_filament_definitions":"blend","filament_colour":["#000000","#ffffff"]})";
    if (oversized)
        settings.resize(17 * 1024 * 1024, ' ');

    const std::string source = std::string(TEST_DATA_DIR) + u8"/test_3mf/Geräte/Büchse.3mf";
    const std::string path = archive.path.u8string();
    REQUIRE(open_zip_reader(&archive.reader, source));
    REQUIRE(open_zip_writer(&archive.writer, path));
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&archive.reader); ++i)
        REQUIRE(mz_zip_writer_add_from_zip_reader(&archive.writer, &archive.reader, i));
    REQUIRE(mz_zip_writer_add_mem(&archive.writer, "Metadata/project_settings.config",
                                  settings.data(), settings.size(), MZ_DEFAULT_COMPRESSION));
    REQUIRE(mz_zip_writer_finalize_archive(&archive.writer));
    REQUIRE(close_zip_writer(&archive.writer));

    Model model;
    DynamicPrintConfig config;
    ConfigSubstitutionContext substitutions{ForwardCompatibilitySubstitutionRule::Disable};
    bool is_bambu = true;
    Semver version;
    ExternalMixedFilamentInfo mixed;
    REQUIRE(load_bbs_3mf(path.c_str(), &config, &substitutions, &model, &archive.plates, &archive.presets,
                         &is_bambu, &version, nullptr, LoadStrategy::LoadModel, nullptr, 0, nullptr, nullptr, nullptr, nullptr, &mixed));
    CHECK_FALSE(is_bambu);
    REQUIRE_FALSE(model.objects.empty());
    CHECK_FALSE(model.mesh().empty());
    if (oversized) {
        CHECK(mixed.empty());
    } else {
        CHECK(mixed.definitions == "blend");
        const std::vector<std::string> expected_colours{"#000000", "#ffffff"};
        CHECK(mixed.physical_colours == expected_colours);
    }
}
