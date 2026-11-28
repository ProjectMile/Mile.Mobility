/*
 * PROJECT:    Mouri Internal Library Essentials
 * FILE:       Mile.Mobility.Test.cpp
 * PURPOSE:    Implementation for Mile.Mobility Tests
 *
 * LICENSE:    The MIT License
 *
 * MAINTAINER: MouriNaruto (Kenji.Mouri@outlook.com)
 */

#include <Windows.h>

#include <Mile.Mobility.Portable.Types.h>
#include <Mile.Mobility.Utilities.FixedInteger.h>
#include <Mile.Mobility.Utilities.MemoryAccess.h>

#include <Mile.Project.Version.h>

#define MILE_MOBILITY_VERSION_UTF8_STRING \
    MILE_PROJECT_VERSION_UTF8_STRING " (Build " \
    MILE_PROJECT_MACRO_TO_UTF8_STRING(MILE_PROJECT_VERSION_BUILD) ")"

#include <cstdio>
#include <cstdlib>

MO_EXTERN_C MO_VOID MoMilePortableTypesTests();
MO_EXTERN_C MO_VOID MoMileFixedIntegerTests();
MO_EXTERN_C MO_VOID MoMileMemoryAccessTests();

int main()
{
    std::printf(
        "Mile.Mobility Tests (Development Use)"
        " " MILE_MOBILITY_VERSION_UTF8_STRING "\n"
        "(c) Kenji Mouri. All rights reserved.\n"
        "\n");

    ::MoMilePortableTypesTests();
    std::printf("\n");

    ::MoMileFixedIntegerTests();
    std::printf("\n");

    ::MoMileMemoryAccessTests();
    std::printf("\n");

    std::printf("All Mile.Mobility Tests executed.\n");

    std::getchar();

    return 0;
}
