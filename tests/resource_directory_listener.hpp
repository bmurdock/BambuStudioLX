#ifndef SLIC3R_TEST_RESOURCE_DIRECTORY_LISTENER_HPP
#define SLIC3R_TEST_RESOURCE_DIRECTORY_LISTENER_HPP

#include "libslic3r/Utils.hpp"

#include <boost/filesystem/path.hpp>

namespace Slic3r::Test {

class ResourceDirectory : public Catch::TestEventListenerBase {
    std::string previous;

public:
    using Catch::TestEventListenerBase::TestEventListenerBase;

    void testRunStarting(const Catch::TestRunInfo &) override
    {
        previous = Slic3r::resources_dir();
        const auto root = boost::filesystem::path(TEST_DATA_DIR).parent_path().parent_path();
        Slic3r::set_resources_dir((root / "resources").string());
    }

    void testRunEnded(const Catch::TestRunStats &) override { Slic3r::set_resources_dir(previous); }
};

} // namespace Slic3r::Test

#endif // SLIC3R_TEST_RESOURCE_DIRECTORY_LISTENER_HPP
