// Task-local hardware validation guard. Not a production discovery policy.
#pragma once

#include <cstdlib>
#include <limits.h>
#include <regex>
#include <string>

namespace librealsense { namespace platform {
inline bool hkr_task_usb_path_allowed(
    std::string const & path,
    std::string const & usb_root = "/sys/bus/usb/devices" )
{
    auto const selected = std::getenv( "HKR_RSUSB_USB_PATH" );
    if( ! selected )
        return true;
    static std::regex const valid_path( "[0-9]+-[0-9]+(\\.[0-9]+)*" );
    if( ! std::regex_match( selected, valid_path ) )
        return false;
    char target[PATH_MAX], candidate[PATH_MAX];
    if( ! ::realpath( ( usb_root + "/" + selected ).c_str(), target )
        || ! ::realpath( path.c_str(), candidate ) )
        return false;
    std::string const parent( target ), actual( candidate );
    if( actual == parent )
        return true;
    std::string const interface_prefix = parent + "/" + selected + ":";
    return actual.compare( 0, interface_prefix.size(), interface_prefix ) == 0;
}
} }
