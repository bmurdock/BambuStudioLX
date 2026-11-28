#define CATCH_CONFIG_NO_WINDOWS_SEH
#include <catch_main.hpp>

#include "libslic3r/libslic3r.h"
#include "resource_directory_listener.hpp"

using ResourceDirectory = Slic3r::Test::ResourceDirectory;
CATCH_REGISTER_LISTENER(ResourceDirectory)
