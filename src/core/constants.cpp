#include "core/constants.h"
#include <glibmm.h>
// namespace fs = std::filesystem;
std::string core::get_home_dir()
{
    return Glib::get_home_dir();
}
