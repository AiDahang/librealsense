// License: Apache 2.0. See LICENSE file in root directory.
// Copyright(c) 2026 RealSense, Inc. All Rights Reserved.

//#test:donotrun:!linux

#include <unit-tests/catch.h>

#ifdef RS2_USE_V4L2_BACKEND
#include <src/linux/v4l-mipi-logic.h>
#include <src/librealsense-exception.h>
#include <linux/videodev2.h>
#include <cerrno>
#include <vector>

using namespace librealsense::platform::v4l_mipi_logic;

namespace
{
v4l2_query_ext_ctrl ae_policy_range()
{
    v4l2_query_ext_ctrl range{};
    range.id = V4L2_CTRL_CLASS_CAMERA | 0x4025;
    range.type = V4L2_CTRL_TYPE_MENU;
    range.minimum = 0;
    range.maximum = 3;
    range.step = 1;
    range.default_value = RS2_COLORED_IR_AUTO_EXPOSURE_HYBRID;
    return range;
}

std::vector< int > enumerate( const v4l2_query_ext_ctrl & range )
{
    std::vector< int > values;
    for( auto value = range.minimum; value <= range.maximum; value += range.step )
        values.push_back( static_cast< int >( value ) );
    return values;
}
}

TEST_CASE( "MIPI AE menu excludes the firmware's skipped Auto entry", "[mipi][ae-policy]" )
{
    auto range = ae_policy_range();
    trim_menu_bounds( range, [&]( v4l2_querymenu & menu ) {
        CHECK( menu.id == range.id );
        if( menu.index == 0 )
        {
            errno = EINVAL; // descriptor skip mask: bit 0
            return -1;
        }
        return 0;
    } );
    CHECK( range.minimum == 1 );
    CHECK( range.maximum == 3 );
    CHECK( range.step == 1 );
    CHECK( range.default_value == 3 );
    // The range-based SDK/Viewer enumeration must not offer Auto=0.
    const std::vector< int > expected = { RS2_COLORED_IR_AUTO_EXPOSURE_DEPTH_PRIORITY,
                                         RS2_COLORED_IR_AUTO_EXPOSURE_COLOR_PRIORITY,
                                         RS2_COLORED_IR_AUTO_EXPOSURE_HYBRID };
    CHECK( enumerate( range ) == expected );
}

TEST_CASE( "MIPI keeps Auto when legacy firmware actually publishes it", "[mipi][ae-policy]" )
{
    auto range = ae_policy_range();
    trim_menu_bounds( range, []( v4l2_querymenu & ) { return 0; } );
    const std::vector< int > expected = { 0, 1, 2, 3 };
    CHECK( enumerate( range ) == expected );
}

TEST_CASE( "MIPI trims multiple skipped menu endpoints", "[mipi]" )
{
    auto range = ae_policy_range();
    range.maximum = 6;
    range.default_value = 2;
    SECTION( "string menu" ) { range.type = V4L2_CTRL_TYPE_MENU; }
    SECTION( "integer menu" ) { range.type = V4L2_CTRL_TYPE_INTEGER_MENU; }
    trim_menu_bounds( range, []( v4l2_querymenu & menu ) {
        if( menu.index >= 2 && menu.index <= 4 )
            return 0;
        errno = EINVAL;
        return -1;
    } );
    const std::vector< int > expected = { 2, 3, 4 };
    CHECK( enumerate( range ) == expected );
    CHECK( range.default_value == 2 );
}

TEST_CASE( "MIPI non-menu XUs do not issue QUERYMENU", "[mipi]" )
{
    auto range = ae_policy_range();
    range.type = V4L2_CTRL_TYPE_INTEGER;
    trim_menu_bounds( range, []( v4l2_querymenu & ) {
        FAIL( "QUERYMENU called for an integer control" );
        return -1;
    } );
    CHECK( range.minimum == 0 );
    CHECK( range.maximum == 3 );
}

TEST_CASE( "MIPI does not silently expose an empty or unreadable menu", "[mipi]" )
{
    auto range = ae_policy_range();
    SECTION( "all entries skipped" )
    {
        CHECK_THROWS_AS( trim_menu_bounds( range, []( v4l2_querymenu & ) {
            errno = EINVAL;
            return -1;
        } ), librealsense::linux_backend_exception );
    }
    SECTION( "I/O failure is not a skipped entry" )
    {
        CHECK_THROWS_AS( trim_menu_bounds( range, []( v4l2_querymenu & ) {
            errno = EIO;
            return -1;
        } ), librealsense::linux_backend_exception );
    }
}
#endif
