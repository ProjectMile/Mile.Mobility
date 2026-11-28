/*
 * PROJECT:    Mouri Internal Library Essentials
 * FILE:       Mile.Mobility.Portable.Types.Tests.cpp
 * PURPOSE:    Implementation for Mile.Mobility.Portable.Types Tests
 *
 * LICENSE:    The MIT License
 *
 * MAINTAINER: MouriNaruto (Kenji.Mouri@outlook.com)
 */

#include <Windows.h>

#include <Mile.Mobility.Portable.Types.h>

#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <limits>
#include <source_location>
#include <string_view>
#include <type_traits>

namespace
{
    [[noreturn]] inline void Fail(
        std::string_view Message = {},
        std::source_location const& Location =
        std::source_location::current())
    {
        std::fprintf(stderr, "Test failed: ");
        std::fwrite(Message.data(), 1, Message.size(), stderr);
        std::fprintf(
            stderr,
            " (%s:%u, function %s)\n",
            Location.file_name(),
            Location.line(),
            Location.function_name());
        std::fflush(stderr);
        std::abort();
    }

    inline void Check(
        bool Condition,
        std::string_view Message = {},
        std::source_location const& Location =
        std::source_location::current())
    {
        if (!Condition)
        {
            Fail(Message, Location);
        }
    }

    template <typename LeftType, typename RightType>
    constexpr bool EqualSigned(
        LeftType Left,
        RightType Right)
    {
        return static_cast<MO_INT64>(Left) == static_cast<MO_INT64>(Right);
    }

    template <typename LeftType, typename RightType>
    constexpr bool EqualUnsigned(
        LeftType Left,
        RightType Right)
    {
        return static_cast<MO_UINT64>(Left) == static_cast<MO_UINT64>(Right);
    }

    struct PortableLayoutSample
    {
        MO_UINT8 First;
        MO_UINT32 Second;
        MO_UINT64 Third;
    };

    MO_DECLARE_HANDLE(MO_SAMPLE_HANDLE);

    struct MO_DECLSPEC_ALIGN(16) PortableAlignedSample
    {
        MO_UINT8 Value[16];
    };
}

namespace
{
    void MoMilePortableTypesFundamentalConstantsTest()
    {
        Check(MO_NULL == nullptr, "MO_NULL must equal nullptr");
        Check(MO_NULL == NULL, "MO_NULL must equal C NULL");

        Check(sizeof(MO_BOOL) == 1u, "MO_BOOL size must be 1 byte");
        Check(
            sizeof(MO_BOOL) == sizeof(BOOLEAN),
            "MO_BOOL size must match Windows BOOLEAN");
        Check(
            std::is_same_v<MO_BOOL, BOOLEAN>,
            "MO_BOOL type must match Windows BOOLEAN");
        Check(
            std::is_same_v<PMO_BOOL, PBOOLEAN>,
            "PMO_BOOL type must match Windows PBOOLEAN");
        Check(
            std::is_unsigned_v<MO_BOOL>,
            "MO_BOOL must be an unsigned integer type");

        Check(EqualSigned(MO_FALSE, 0), "MO_FALSE must equal 0");
        Check(EqualSigned(MO_TRUE, 1), "MO_TRUE must equal 1");
        Check(
            EqualSigned(MO_FALSE, FALSE),
            "MO_FALSE must match Windows FALSE");
        Check(
            EqualSigned(MO_TRUE, TRUE),
            "MO_TRUE must match Windows TRUE");
        Check(
            EqualSigned(MO_FALSE, false),
            "MO_FALSE must match C++ false");
        Check(
            EqualSigned(MO_TRUE, true),
            "MO_TRUE must match C++ true");

        Check(
            std::is_same_v<MO_VOID, void>,
            "MO_VOID must match void");
        Check(
            std::is_same_v<MO_VOID, VOID>,
            "MO_VOID must match Windows VOID");
        Check(
            std::is_same_v<MO_POINTER, void*>,
            "MO_POINTER must match void*");
        Check(
            std::is_same_v<MO_POINTER, PVOID>,
            "MO_POINTER must match Windows PVOID");
        Check(
            std::is_same_v<PMO_POINTER, PVOID*>,
            "PMO_POINTER must match Windows PVOID*");
        Check(
            std::is_same_v<MO_CONSTANT_POINTER, const void*>,
            "MO_CONSTANT_POINTER must match const void*");
        Check(
            std::is_same_v<MO_CONSTANT_POINTER, LPCVOID>,
            "MO_CONSTANT_POINTER must match Windows LPCVOID");

        Check(sizeof(MO_GUID) == 16u, "MO_GUID size must be 16 bytes");
        Check(
            sizeof(MO_GUID) == sizeof(GUID),
            "MO_GUID size must match Windows GUID");
        Check(
            alignof(MO_GUID) == alignof(GUID),
            "MO_GUID alignment must match Windows GUID");
        Check(
            std::is_same_v<MO_GUID, GUID>,
            "MO_GUID must alias Windows GUID when GUID_DEFINED is active");
        Check(
            std::is_same_v<PMO_GUID, GUID*> &&
            std::is_same_v<PMO_GUID, LPGUID> &&
            std::is_same_v<const MO_GUID*, LPCGUID>,
            "PMO_GUID must match Windows GUID* and LPGUID");
        Check(
            MO_FIELD_OFFSET(MO_GUID, Data1) == offsetof(GUID, Data1) &&
            MO_FIELD_OFFSET(MO_GUID, Data2) == offsetof(GUID, Data2) &&
            MO_FIELD_OFFSET(MO_GUID, Data3) == offsetof(GUID, Data3) &&
            MO_FIELD_OFFSET(MO_GUID, Data4) == offsetof(GUID, Data4),
            "MO_GUID field offsets must match Windows GUID");

        Check(
            EqualSigned(MO_ANYSIZE_ARRAY, ANYSIZE_ARRAY),
            "MO_ANYSIZE_ARRAY must match Windows ANYSIZE_ARRAY");

        Check(
            EqualUnsigned(
                MO_FIELD_OFFSET(PortableLayoutSample, First),
                offsetof(PortableLayoutSample, First)) &&
            EqualUnsigned(
                MO_FIELD_OFFSET(PortableLayoutSample, Second),
                offsetof(PortableLayoutSample, Second)) &&
            EqualUnsigned(
                MO_FIELD_OFFSET(PortableLayoutSample, Third),
                offsetof(PortableLayoutSample, Third)),
            "MO_FIELD_OFFSET must match C offsetof");
        Check(
            EqualUnsigned(
                MO_FIELD_OFFSET(PortableLayoutSample, Second),
                FIELD_OFFSET(PortableLayoutSample, Second)) &&
            EqualUnsigned(
                MO_FIELD_OFFSET(PortableLayoutSample, Third),
                FIELD_OFFSET(PortableLayoutSample, Third)),
            "MO_FIELD_OFFSET must match Windows FIELD_OFFSET");
        Check(
            EqualUnsigned(
                MO_FIELD_SIZE(PortableLayoutSample, Second),
                RTL_FIELD_SIZE(PortableLayoutSample, Second)),
            "MO_FIELD_SIZE must match Windows RTL_FIELD_SIZE");
        Check(
            EqualUnsigned(
                MO_FIELD_SIZE_THROUGH(PortableLayoutSample, Second),
                RTL_SIZEOF_THROUGH_FIELD(PortableLayoutSample, Second)),
            "MO_FIELD_SIZE_THROUGH must match RTL_SIZEOF_THROUGH_FIELD");

        PortableLayoutSample SampleInstance = {};
        for (MO_UINTN Size = 0; Size <= sizeof(PortableLayoutSample); ++Size)
        {
            Check(
                MO_FIELD_CONTAINS(&SampleInstance, Size, First) ==
                RTL_CONTAINS_FIELD(&SampleInstance, Size, First) &&
                MO_FIELD_CONTAINS(&SampleInstance, Size, Second) ==
                RTL_CONTAINS_FIELD(&SampleInstance, Size, Second) &&
                MO_FIELD_CONTAINS(&SampleInstance, Size, Third) ==
                RTL_CONTAINS_FIELD(&SampleInstance, Size, Third),
                "MO_FIELD_CONTAINS must match Windows RTL_CONTAINS_FIELD");
        }

        MO_UINT32 SampleArray[7] = {};
        Check(
            EqualUnsigned(MO_ARRAY_SIZE(SampleArray), ARRAYSIZE(SampleArray)),
            "MO_ARRAY_SIZE must match Windows ARRAYSIZE");
        Check(
            EqualUnsigned(MO_ARRAY_SIZE(SampleArray), _countof(SampleArray)),
            "MO_ARRAY_SIZE must match CRT _countof");

        Check(
            sizeof(MO_SAMPLE_HANDLE) == sizeof(HANDLE),
            "MO_DECLARE_HANDLE size must match Windows HANDLE");
        Check(
            alignof(PortableAlignedSample) == 16u,
            "MO_DECLSPEC_ALIGN(16) must enforce 16-byte alignment");
        Check(
            sizeof(MO_VARIABLE_ARGUMENT_LIST) == sizeof(va_list),
            "MO_VARIABLE_ARGUMENT_LIST size must match C va_list");

        std::printf(
            "MoMilePortableTypesFundamentalConstantsTest passed.\n");
    }

    void MoMilePortableTypesFixedIntegerConstantsTest()
    {
        Check(
            sizeof(MO_INT8) == 1u && std::is_signed_v<MO_INT8> &&
            std::is_same_v<MO_INT8, std::int8_t> &&
            std::is_same_v<MO_INT8, INT8> &&
            std::is_same_v<PMO_INT8, INT8*>,
            "MO_INT8 must match int8_t and Windows INT8");
        Check(
            sizeof(MO_INT16) == 2u && std::is_signed_v<MO_INT16> &&
            std::is_same_v<MO_INT16, std::int16_t> &&
            std::is_same_v<MO_INT16, INT16> &&
            std::is_same_v<PMO_INT16, INT16*>,
            "MO_INT16 must match int16_t and Windows INT16");
        Check(
            sizeof(MO_INT32) == 4u && std::is_signed_v<MO_INT32> &&
            std::is_same_v<MO_INT32, std::int32_t> &&
            std::is_same_v<MO_INT32, INT32> &&
            std::is_same_v<PMO_INT32, INT32*>,
            "MO_INT32 must match int32_t and Windows INT32");
        Check(
            sizeof(MO_INT64) == 8u && std::is_signed_v<MO_INT64> &&
            std::is_same_v<MO_INT64, std::int64_t> &&
            std::is_same_v<MO_INT64, INT64> &&
            std::is_same_v<PMO_INT64, INT64*>,
            "MO_INT64 must match int64_t and Windows INT64");

        Check(
            sizeof(MO_UINT8) == 1u && std::is_unsigned_v<MO_UINT8> &&
            std::is_same_v<MO_UINT8, std::uint8_t> &&
            std::is_same_v<MO_UINT8, UINT8> &&
            std::is_same_v<MO_UINT8, BYTE> &&
            std::is_same_v<PMO_UINT8, UINT8*>,
            "MO_UINT8 must match uint8_t and Windows UINT8/BYTE");
        Check(
            sizeof(MO_UINT16) == 2u && std::is_unsigned_v<MO_UINT16> &&
            std::is_same_v<MO_UINT16, std::uint16_t> &&
            std::is_same_v<MO_UINT16, UINT16> &&
            std::is_same_v<MO_UINT16, WORD> &&
            std::is_same_v<PMO_UINT16, UINT16*>,
            "MO_UINT16 must match uint16_t and Windows UINT16/WORD");
        Check(
            sizeof(MO_UINT32) == 4u && std::is_unsigned_v<MO_UINT32> &&
            std::is_same_v<MO_UINT32, std::uint32_t> &&
            std::is_same_v<MO_UINT32, UINT32> &&
            sizeof(MO_UINT32) == sizeof(DWORD) &&
            std::is_same_v<PMO_UINT32, UINT32*>,
            "MO_UINT32 must match uint32_t and Windows UINT32");
        Check(
            sizeof(MO_UINT64) == 8u && std::is_unsigned_v<MO_UINT64> &&
            std::is_same_v<MO_UINT64, std::uint64_t> &&
            std::is_same_v<MO_UINT64, UINT64> &&
            std::is_same_v<MO_UINT64, DWORD64> &&
            std::is_same_v<PMO_UINT64, UINT64*>,
            "MO_UINT64 must match uint64_t and Windows UINT64/DWORD64");

        Check(
            EqualSigned(MO_INT8_MIN, INT8_MIN) &&
            EqualSigned(MO_INT8_MIN, SCHAR_MIN) &&
            EqualSigned(MO_INT8_MIN, MININT8) &&
            EqualSigned(MO_INT8_MIN, (std::numeric_limits<MO_INT8>::min)()),
            "MO_INT8_MIN must match INT8_MIN, SCHAR_MIN, and MININT8");
        Check(
            EqualSigned(MO_INT8_MAX, INT8_MAX) &&
            EqualSigned(MO_INT8_MAX, SCHAR_MAX) &&
            EqualSigned(MO_INT8_MAX, MAXINT8) &&
            EqualSigned(MO_INT8_MAX, (std::numeric_limits<MO_INT8>::max)()),
            "MO_INT8_MAX must match INT8_MAX, SCHAR_MAX, and MAXINT8");

        Check(
            EqualSigned(MO_INT16_MIN, INT16_MIN) &&
            EqualSigned(MO_INT16_MIN, SHRT_MIN) &&
            EqualSigned(MO_INT16_MIN, MININT16) &&
            EqualSigned(MO_INT16_MIN, (std::numeric_limits<MO_INT16>::min)()),
            "MO_INT16_MIN must match INT16_MIN, SHRT_MIN, and MININT16");
        Check(
            EqualSigned(MO_INT16_MAX, INT16_MAX) &&
            EqualSigned(MO_INT16_MAX, SHRT_MAX) &&
            EqualSigned(MO_INT16_MAX, MAXINT16) &&
            EqualSigned(MO_INT16_MAX, (std::numeric_limits<MO_INT16>::max)()),
            "MO_INT16_MAX must match INT16_MAX, SHRT_MAX, and MAXINT16");

        Check(
            EqualSigned(MO_INT32_MIN, INT32_MIN) &&
            EqualSigned(MO_INT32_MIN, INT_MIN) &&
            EqualSigned(MO_INT32_MIN, MININT32) &&
            EqualSigned(MO_INT32_MIN, (std::numeric_limits<MO_INT32>::min)()),
            "MO_INT32_MIN must match INT32_MIN, INT_MIN, and MININT32");
        Check(
            EqualSigned(MO_INT32_MAX, INT32_MAX) &&
            EqualSigned(MO_INT32_MAX, INT_MAX) &&
            EqualSigned(MO_INT32_MAX, MAXINT32) &&
            EqualSigned(MO_INT32_MAX, (std::numeric_limits<MO_INT32>::max)()),
            "MO_INT32_MAX must match INT32_MAX, INT_MAX, and MAXINT32");

        Check(
            EqualSigned(MO_INT64_MIN, INT64_MIN) &&
            EqualSigned(MO_INT64_MIN, LLONG_MIN) &&
            EqualSigned(MO_INT64_MIN, MININT64) &&
            EqualSigned(MO_INT64_MIN, (std::numeric_limits<MO_INT64>::min)()),
            "MO_INT64_MIN must match INT64_MIN, LLONG_MIN, and MININT64");
        Check(
            EqualSigned(MO_INT64_MAX, INT64_MAX) &&
            EqualSigned(MO_INT64_MAX, LLONG_MAX) &&
            EqualSigned(MO_INT64_MAX, MAXINT64) &&
            EqualSigned(MO_INT64_MAX, (std::numeric_limits<MO_INT64>::max)()),
            "MO_INT64_MAX must match INT64_MAX, LLONG_MAX, and MAXINT64");

        Check(
            EqualUnsigned(MO_UINT8_MAX, UINT8_MAX) &&
            EqualUnsigned(MO_UINT8_MAX, UCHAR_MAX) &&
            EqualUnsigned(MO_UINT8_MAX, MAXUINT8) &&
            EqualUnsigned(
                MO_UINT8_MAX,
                (std::numeric_limits<MO_UINT8>::max)()),
            "MO_UINT8_MAX must match UINT8_MAX, UCHAR_MAX, and MAXUINT8");
        Check(
            EqualUnsigned(MO_UINT16_MAX, UINT16_MAX) &&
            EqualUnsigned(MO_UINT16_MAX, USHRT_MAX) &&
            EqualUnsigned(MO_UINT16_MAX, MAXUINT16) &&
            EqualUnsigned(
                MO_UINT16_MAX,
                (std::numeric_limits<MO_UINT16>::max)()),
            "MO_UINT16_MAX must match UINT16_MAX, USHRT_MAX, and MAXUINT16");
        Check(
            EqualUnsigned(MO_UINT32_MAX, UINT32_MAX) &&
            EqualUnsigned(MO_UINT32_MAX, UINT_MAX) &&
            EqualUnsigned(MO_UINT32_MAX, MAXUINT32) &&
            EqualUnsigned(
                MO_UINT32_MAX,
                (std::numeric_limits<MO_UINT32>::max)()),
            "MO_UINT32_MAX must match UINT32_MAX, UINT_MAX, and MAXUINT32");
        Check(
            EqualUnsigned(MO_UINT64_MAX, UINT64_MAX) &&
            EqualUnsigned(MO_UINT64_MAX, ULLONG_MAX) &&
            EqualUnsigned(MO_UINT64_MAX, MAXUINT64) &&
            EqualUnsigned(
                MO_UINT64_MAX,
                (std::numeric_limits<MO_UINT64>::max)()),
            "MO_UINT64_MAX must match UINT64_MAX, ULLONG_MAX, and MAXUINT64");

        Check(
            EqualUnsigned(MO_INT8_WIDTH, sizeof(MO_INT8) * CHAR_BIT) &&
            EqualUnsigned(MO_INT16_WIDTH, sizeof(MO_INT16) * CHAR_BIT) &&
            EqualUnsigned(MO_INT32_WIDTH, sizeof(MO_INT32) * CHAR_BIT) &&
            EqualUnsigned(MO_INT64_WIDTH, sizeof(MO_INT64) * CHAR_BIT) &&
            EqualUnsigned(MO_UINT8_WIDTH, sizeof(MO_UINT8) * CHAR_BIT) &&
            EqualUnsigned(MO_UINT16_WIDTH, sizeof(MO_UINT16) * CHAR_BIT) &&
            EqualUnsigned(MO_UINT32_WIDTH, sizeof(MO_UINT32) * CHAR_BIT) &&
            EqualUnsigned(MO_UINT64_WIDTH, sizeof(MO_UINT64) * CHAR_BIT),
            "MO_*_WIDTH constants must match bit widths from CHAR_BIT");

#ifdef INT8_WIDTH
        Check(
            EqualSigned(MO_INT8_WIDTH, INT8_WIDTH) &&
            EqualSigned(MO_INT16_WIDTH, INT16_WIDTH) &&
            EqualSigned(MO_INT32_WIDTH, INT32_WIDTH) &&
            EqualSigned(MO_INT64_WIDTH, INT64_WIDTH) &&
            EqualSigned(MO_UINT8_WIDTH, UINT8_WIDTH) &&
            EqualSigned(MO_UINT16_WIDTH, UINT16_WIDTH) &&
            EqualSigned(MO_UINT32_WIDTH, UINT32_WIDTH) &&
            EqualSigned(MO_UINT64_WIDTH, UINT64_WIDTH),
            "MO_*_WIDTH constants must match C23 <stdint.h> *_WIDTH macros");
#endif

        Check(
            EqualSigned(MO_INT8_C(127), INT8_C(127)) &&
            EqualSigned(MO_INT16_C(32767), INT16_C(32767)) &&
            EqualSigned(MO_INT32_C(2147483647), INT32_C(2147483647)) &&
            EqualSigned(
                MO_INT64_C(9223372036854775807),
                INT64_C(9223372036854775807)),
            "MO_INT*_C macros must match C <stdint.h> INT*_C macros");
        Check(
            EqualUnsigned(MO_UINT8_C(255), UINT8_C(255)) &&
            EqualUnsigned(MO_UINT16_C(65535), UINT16_C(65535)) &&
            EqualUnsigned(MO_UINT32_C(4294967295), UINT32_C(4294967295)) &&
            EqualUnsigned(
                MO_UINT64_C(18446744073709551615),
                UINT64_C(18446744073709551615)),
            "MO_UINT*_C macros must match C <stdint.h> UINT*_C macros");

        std::printf(
            "MoMilePortableTypesFixedIntegerConstantsTest passed.\n");
    }

    void MoMilePortableTypesNativeIntegerConstantsTest()
    {
        Check(
            EqualUnsigned(MO_POINTER_SIZE, sizeof(void*)) &&
            EqualUnsigned(MO_POINTER_SIZE, sizeof(MO_POINTER)) &&
            EqualUnsigned(MO_POINTER_SIZE, sizeof(PVOID)) &&
            EqualUnsigned(MO_POINTER_SIZE, sizeof(HANDLE)),
            "MO_POINTER_SIZE must match pointer size");
        Check(
            EqualUnsigned(MO_POINTER_WIDTH, sizeof(void*) * CHAR_BIT),
            "MO_POINTER_WIDTH must match pointer bit width");

        Check(
            std::is_signed_v<MO_INTN> &&
            sizeof(MO_INTN) == MO_POINTER_SIZE &&
            sizeof(MO_INTN) == sizeof(std::intptr_t) &&
            sizeof(MO_INTN) == sizeof(std::ptrdiff_t) &&
            sizeof(MO_INTN) == sizeof(INT_PTR) &&
            sizeof(MO_INTN) == sizeof(LONG_PTR) &&
            sizeof(MO_INTN) == sizeof(SSIZE_T) &&
            std::is_same_v<PMO_INTN, MO_INTN*>,
            "MO_INTN must match native signed pointer-sized integer");

        Check(
            std::is_unsigned_v<MO_UINTN> &&
            sizeof(MO_UINTN) == MO_POINTER_SIZE &&
            sizeof(MO_UINTN) == sizeof(std::uintptr_t) &&
            sizeof(MO_UINTN) == sizeof(std::size_t) &&
            sizeof(MO_UINTN) == sizeof(UINT_PTR) &&
            sizeof(MO_UINTN) == sizeof(ULONG_PTR) &&
            sizeof(MO_UINTN) == sizeof(SIZE_T) &&
            std::is_same_v<PMO_UINTN, MO_UINTN*>,
            "MO_UINTN must match native unsigned pointer-sized integer");

        Check(
            EqualSigned(MO_INTN_MIN, INTPTR_MIN) &&
            EqualSigned(MO_INTN_MIN, PTRDIFF_MIN) &&
            EqualSigned(MO_INTN_MIN, MININT_PTR) &&
            EqualSigned(MO_INTN_MIN, MINLONG_PTR) &&
            EqualSigned(MO_INTN_MIN, (std::numeric_limits<MO_INTN>::min)()),
            "MO_INTN_MIN must match INTPTR_MIN, PTRDIFF_MIN, and MININT_PTR");
        Check(
            EqualSigned(MO_INTN_MAX, INTPTR_MAX) &&
            EqualSigned(MO_INTN_MAX, PTRDIFF_MAX) &&
            EqualSigned(MO_INTN_MAX, MAXINT_PTR) &&
            EqualSigned(MO_INTN_MAX, MAXLONG_PTR) &&
            EqualSigned(MO_INTN_MAX, (std::numeric_limits<MO_INTN>::max)()),
            "MO_INTN_MAX must match INTPTR_MAX, PTRDIFF_MAX, and MAXINT_PTR");
        Check(
            EqualUnsigned(MO_UINTN_MAX, UINTPTR_MAX) &&
            EqualUnsigned(MO_UINTN_MAX, SIZE_MAX) &&
            EqualUnsigned(MO_UINTN_MAX, MAXUINT_PTR) &&
            EqualUnsigned(MO_UINTN_MAX, MAXULONG_PTR) &&
            EqualUnsigned(
                MO_UINTN_MAX,
                (std::numeric_limits<MO_UINTN>::max)()),
            "MO_UINTN_MAX must match UINTPTR_MAX, SIZE_MAX, and MAXUINT_PTR");

        Check(
            EqualUnsigned(MO_INTN_WIDTH, MO_POINTER_WIDTH) &&
            EqualUnsigned(MO_UINTN_WIDTH, MO_POINTER_WIDTH) &&
            EqualUnsigned(MO_INTN_WIDTH, sizeof(MO_INTN) * CHAR_BIT) &&
            EqualUnsigned(MO_UINTN_WIDTH, sizeof(MO_UINTN) * CHAR_BIT),
            "MO_INTN_WIDTH and MO_UINTN_WIDTH must match MO_POINTER_WIDTH");

#ifdef INTPTR_WIDTH
        Check(
            EqualSigned(MO_INTN_WIDTH, INTPTR_WIDTH) &&
            EqualSigned(MO_UINTN_WIDTH, UINTPTR_WIDTH),
            "MO_INTN_WIDTH/MO_UINTN_WIDTH must match INTPTR/UINTPTR_WIDTH");
#endif

        Check(
            EqualSigned(MO_INTN_C(42), static_cast<MO_INTN>(42)) &&
            EqualUnsigned(MO_UINTN_C(42), static_cast<MO_UINTN>(42u)),
            "MO_INTN_C and MO_UINTN_C must produce expected values");

        std::printf(
            "MoMilePortableTypesNativeIntegerConstantsTest passed.\n");
    }

    void MoMilePortableTypesFloatingPointConstantsTest()
    {
        Check(
            sizeof(MO_FP32) == 4u &&
            std::is_same_v<MO_FP32, float> &&
            std::is_same_v<MO_FP32, FLOAT> &&
            std::is_same_v<PMO_FP32, float*>,
            "MO_FP32 must match float and Windows FLOAT");
        Check(
            sizeof(MO_FP64) == 8u &&
            std::is_same_v<MO_FP64, double> &&
            std::is_same_v<PMO_FP64, double*>,
            "MO_FP64 must match double");

        Check(
            std::isinf(MO_FP_INFINITY) &&
            !std::signbit(MO_FP_INFINITY) &&
            MO_FP_INFINITY == INFINITY &&
            MO_FP_INFINITY == HUGE_VALF &&
            MO_FP_INFINITY == std::numeric_limits<MO_FP32>::infinity(),
            "MO_FP_INFINITY must match C INFINITY and +infinity");
        Check(
            std::isnan(MO_FP_NAN),
            "MO_FP_NAN must be a NaN value");

#ifdef MO_FP32_SNAN
        Check(
            std::isnan(MO_FP32_SNAN),
            "MO_FP32_SNAN must be a NaN value");
#endif
#ifdef MO_FP64_SNAN
        Check(
            std::isnan(MO_FP64_SNAN),
            "MO_FP64_SNAN must be a NaN value");
#endif

        Check(
            EqualSigned(MO_FP_RADIX, FLT_RADIX) &&
            EqualSigned(MO_FP_RADIX, std::numeric_limits<MO_FP32>::radix),
            "MO_FP_RADIX must match FLT_RADIX");
        Check(
            EqualSigned(MO_FP_EVAL_METHOD, FLT_EVAL_METHOD),
            "MO_FP_EVAL_METHOD must match FLT_EVAL_METHOD");
        Check(
            EqualSigned(MO_FP_ROUNDS, 1) &&
            EqualSigned(MO_FP_ROUNDS, FLT_ROUNDS),
            "MO_FP_ROUNDS must match default FLT_ROUNDS");

        Check(
            EqualSigned(MO_FP32_DECIMAL_DIG, FLT_DECIMAL_DIG) &&
            EqualSigned(
                MO_FP32_DECIMAL_DIG,
                std::numeric_limits<MO_FP32>::max_digits10),
            "MO_FP32_DECIMAL_DIG must match FLT_DECIMAL_DIG");
        Check(
            EqualSigned(MO_FP32_DIG, FLT_DIG) &&
            EqualSigned(MO_FP32_DIG, std::numeric_limits<MO_FP32>::digits10),
            "MO_FP32_DIG must match FLT_DIG");
        Check(
            MO_FP32_EPSILON == FLT_EPSILON &&
            MO_FP32_EPSILON == std::numeric_limits<MO_FP32>::epsilon(),
            "MO_FP32_EPSILON must match FLT_EPSILON");
        Check(
            EqualSigned(MO_FP32_HAS_SUBNORM, FLT_HAS_SUBNORM),
            "MO_FP32_HAS_SUBNORM must match FLT_HAS_SUBNORM");
        Check(
            EqualSigned(MO_FP32_MANT_DIG, FLT_MANT_DIG) &&
            EqualSigned(
                MO_FP32_MANT_DIG,
                std::numeric_limits<MO_FP32>::digits),
            "MO_FP32_MANT_DIG must match FLT_MANT_DIG");
        Check(
            MO_FP32_MAX == FLT_MAX &&
            MO_FP32_MAX == (std::numeric_limits<MO_FP32>::max)(),
            "MO_FP32_MAX must match FLT_MAX");
        Check(
            EqualSigned(MO_FP32_MAX_10_EXP, FLT_MAX_10_EXP) &&
            EqualSigned(
                MO_FP32_MAX_10_EXP,
                std::numeric_limits<MO_FP32>::max_exponent10),
            "MO_FP32_MAX_10_EXP must match FLT_MAX_10_EXP");
        Check(
            EqualSigned(MO_FP32_MAX_EXP, FLT_MAX_EXP) &&
            EqualSigned(
                MO_FP32_MAX_EXP,
                std::numeric_limits<MO_FP32>::max_exponent),
            "MO_FP32_MAX_EXP must match FLT_MAX_EXP");
        Check(
            MO_FP32_MIN == FLT_MIN &&
            MO_FP32_MIN == (std::numeric_limits<MO_FP32>::min)(),
            "MO_FP32_MIN must match FLT_MIN");
        Check(
            EqualSigned(MO_FP32_MIN_10_EXP, FLT_MIN_10_EXP) &&
            EqualSigned(
                MO_FP32_MIN_10_EXP,
                std::numeric_limits<MO_FP32>::min_exponent10),
            "MO_FP32_MIN_10_EXP must match FLT_MIN_10_EXP");
        Check(
            EqualSigned(MO_FP32_MIN_EXP, FLT_MIN_EXP) &&
            EqualSigned(
                MO_FP32_MIN_EXP,
                std::numeric_limits<MO_FP32>::min_exponent),
            "MO_FP32_MIN_EXP must match FLT_MIN_EXP");
        Check(
            MO_FP32_TRUE_MIN == FLT_TRUE_MIN &&
            MO_FP32_TRUE_MIN == std::numeric_limits<MO_FP32>::denorm_min(),
            "MO_FP32_TRUE_MIN must match FLT_TRUE_MIN");

        Check(
            EqualSigned(MO_FP64_DECIMAL_DIG, DBL_DECIMAL_DIG) &&
            EqualSigned(
                MO_FP64_DECIMAL_DIG,
                std::numeric_limits<MO_FP64>::max_digits10),
            "MO_FP64_DECIMAL_DIG must match DBL_DECIMAL_DIG");
        Check(
            EqualSigned(MO_FP64_DIG, DBL_DIG) &&
            EqualSigned(MO_FP64_DIG, std::numeric_limits<MO_FP64>::digits10),
            "MO_FP64_DIG must match DBL_DIG");
        Check(
            MO_FP64_EPSILON == DBL_EPSILON &&
            MO_FP64_EPSILON == std::numeric_limits<MO_FP64>::epsilon(),
            "MO_FP64_EPSILON must match DBL_EPSILON");
        Check(
            EqualSigned(MO_FP64_HAS_SUBNORM, DBL_HAS_SUBNORM),
            "MO_FP64_HAS_SUBNORM must match DBL_HAS_SUBNORM");
        Check(
            EqualSigned(MO_FP64_MANT_DIG, DBL_MANT_DIG) &&
            EqualSigned(
                MO_FP64_MANT_DIG,
                std::numeric_limits<MO_FP64>::digits),
            "MO_FP64_MANT_DIG must match DBL_MANT_DIG");
        Check(
            MO_FP64_MAX == DBL_MAX &&
            MO_FP64_MAX == (std::numeric_limits<MO_FP64>::max)(),
            "MO_FP64_MAX must match DBL_MAX");
        Check(
            EqualSigned(MO_FP64_MAX_10_EXP, DBL_MAX_10_EXP) &&
            EqualSigned(
                MO_FP64_MAX_10_EXP,
                std::numeric_limits<MO_FP64>::max_exponent10),
            "MO_FP64_MAX_10_EXP must match DBL_MAX_10_EXP");
        Check(
            EqualSigned(MO_FP64_MAX_EXP, DBL_MAX_EXP) &&
            EqualSigned(
                MO_FP64_MAX_EXP,
                std::numeric_limits<MO_FP64>::max_exponent),
            "MO_FP64_MAX_EXP must match DBL_MAX_EXP");
        Check(
            MO_FP64_MIN == DBL_MIN &&
            MO_FP64_MIN == (std::numeric_limits<MO_FP64>::min)(),
            "MO_FP64_MIN must match DBL_MIN");
        Check(
            EqualSigned(MO_FP64_MIN_10_EXP, DBL_MIN_10_EXP) &&
            EqualSigned(
                MO_FP64_MIN_10_EXP,
                std::numeric_limits<MO_FP64>::min_exponent10),
            "MO_FP64_MIN_10_EXP must match DBL_MIN_10_EXP");
        Check(
            EqualSigned(MO_FP64_MIN_EXP, DBL_MIN_EXP) &&
            EqualSigned(
                MO_FP64_MIN_EXP,
                std::numeric_limits<MO_FP64>::min_exponent),
            "MO_FP64_MIN_EXP must match DBL_MIN_EXP");
        Check(
            MO_FP64_TRUE_MIN == DBL_TRUE_MIN &&
            MO_FP64_TRUE_MIN == std::numeric_limits<MO_FP64>::denorm_min(),
            "MO_FP64_TRUE_MIN must match DBL_TRUE_MIN");

        std::printf(
            "MoMilePortableTypesFloatingPointConstantsTest passed.\n");
    }

    void MoMilePortableTypesCharacterConstantsTest()
    {
        Check(
            sizeof(MO_CHAR) == 1u &&
            std::is_same_v<MO_CHAR, char> &&
            std::is_same_v<MO_CHAR, CHAR> &&
            std::is_same_v<MO_CONSTANT_CHAR, const char> &&
            std::is_same_v<MO_STRING, LPSTR> &&
            std::is_same_v<MO_CONSTANT_STRING, LPCSTR>,
            "MO_CHAR and narrow string types must match char and Windows SDK");
        Check(
            EqualSigned(MO_CHAR_MIN, CHAR_MIN) &&
            EqualSigned(MO_CHAR_MIN, (std::numeric_limits<MO_CHAR>::min)()),
            "MO_CHAR_MIN must match CHAR_MIN");
        Check(
            EqualSigned(MO_CHAR_MAX, CHAR_MAX) &&
            EqualSigned(MO_CHAR_MAX, (std::numeric_limits<MO_CHAR>::max)()),
            "MO_CHAR_MAX must match CHAR_MAX");
        Check(
            EqualUnsigned(MO_CHAR_WIDTH, CHAR_BIT),
            "MO_CHAR_WIDTH must match CHAR_BIT");

        Check(
            sizeof(MO_WIDE_CHAR) == 2u &&
            sizeof(MO_WIDE_CHAR) == sizeof(WCHAR) &&
            std::is_same_v<MO_WIDE_CHAR, wchar_t> &&
            std::is_same_v<MO_WIDE_CHAR, WCHAR> &&
            std::is_same_v<MO_CONSTANT_WIDE_CHAR, const wchar_t> &&
            std::is_same_v<MO_WIDE_STRING, LPWSTR> &&
            std::is_same_v<MO_CONSTANT_WIDE_STRING, LPCWSTR>,
            "MO_WIDE_CHAR and wide string types must match Windows WCHAR");
        Check(
            EqualUnsigned(MO_WIDE_CHAR_MIN, WCHAR_MIN) &&
            EqualUnsigned(
                MO_WIDE_CHAR_MIN,
                (std::numeric_limits<MO_WIDE_CHAR>::min)()),
            "MO_WIDE_CHAR_MIN must match WCHAR_MIN");
        Check(
            EqualUnsigned(MO_WIDE_CHAR_MAX, WCHAR_MAX) &&
            EqualUnsigned(
                MO_WIDE_CHAR_MAX,
                (std::numeric_limits<MO_WIDE_CHAR>::max)()),
            "MO_WIDE_CHAR_MAX must match WCHAR_MAX");
        Check(
            EqualUnsigned(MO_WIDE_CHAR_WIDTH, sizeof(WCHAR) * CHAR_BIT),
            "MO_WIDE_CHAR_WIDTH must match WCHAR bit width");

        std::printf(
            "MoMilePortableTypesCharacterConstantsTest passed.\n");
    }

    void MoMilePortableTypesResultConstantsTest()
    {
        Check(
            sizeof(MO_RESULT) == sizeof(HRESULT) &&
            alignof(MO_RESULT) == alignof(HRESULT) &&
            std::is_same_v<MO_RESULT, MO_UINT32> &&
            std::is_same_v<PMO_RESULT, MO_UINT32*>,
            "MO_RESULT must match 32-bit HRESULT size and alignment");

        struct ResultMapping
        {
            MO_RESULT PortableValue;
            HRESULT WindowsValue;
            bool ExpectedSuccess;
            const char* Name;
        };

        constexpr ResultMapping Mappings[] =
        {
            {
                MO_RESULT_SUCCESS_OK,
                S_OK,
                true,
                "MO_RESULT_SUCCESS_OK"
            },
            {
                MO_RESULT_SUCCESS_FALSE,
                S_FALSE,
                true,
                "MO_RESULT_SUCCESS_FALSE"
            },
            {
                MO_RESULT_ERROR_UNEXPECTED,
                E_UNEXPECTED,
                false,
                "MO_RESULT_ERROR_UNEXPECTED"
            },
            {
                MO_RESULT_ERROR_NOT_IMPLEMENTED,
                E_NOTIMPL,
                false,
                "MO_RESULT_ERROR_NOT_IMPLEMENTED"
            },
            {
                MO_RESULT_ERROR_OUT_OF_MEMORY,
                E_OUTOFMEMORY,
                false,
                "MO_RESULT_ERROR_OUT_OF_MEMORY"
            },
            {
                MO_RESULT_ERROR_INVALID_PARAMETER,
                E_INVALIDARG,
                false,
                "MO_RESULT_ERROR_INVALID_PARAMETER"
            },
            {
                MO_RESULT_ERROR_NO_INTERFACE,
                E_NOINTERFACE,
                false,
                "MO_RESULT_ERROR_NO_INTERFACE"
            },
            {
                MO_RESULT_ERROR_INVALID_POINTER,
                E_POINTER,
                false,
                "MO_RESULT_ERROR_INVALID_POINTER"
            },
            {
                MO_RESULT_ERROR_INVALID_HANDLE,
                E_HANDLE,
                false,
                "MO_RESULT_ERROR_INVALID_HANDLE"
            },
            {
                MO_RESULT_ERROR_OPERATION_ABORTED,
                E_ABORT,
                false,
                "MO_RESULT_ERROR_OPERATION_ABORTED"
            },
            {
                MO_RESULT_ERROR_FAIL,
                E_FAIL,
                false,
                "MO_RESULT_ERROR_FAIL"
            },
            {
                MO_RESULT_ERROR_ACCESS_DENIED,
                E_ACCESSDENIED,
                false,
                "MO_RESULT_ERROR_ACCESS_DENIED"
            },
            {
                MO_RESULT_ERROR_PENDING,
                E_PENDING,
                false,
                "MO_RESULT_ERROR_PENDING"
            },
            {
                MO_RESULT_ERROR_OUT_OF_BOUNDS,
                E_BOUNDS,
                false,
                "MO_RESULT_ERROR_OUT_OF_BOUNDS"
            },
            {
                MO_RESULT_ERROR_CHANGED_STATE,
                E_CHANGED_STATE,
                false,
                "MO_RESULT_ERROR_CHANGED_STATE"
            },
            {
                MO_RESULT_ERROR_ILLEGAL_STATE_CHANGE,
                E_ILLEGAL_STATE_CHANGE,
                false,
                "MO_RESULT_ERROR_ILLEGAL_STATE_CHANGE"
            },
            {
                MO_RESULT_ERROR_ILLEGAL_METHOD_CALL,
                E_ILLEGAL_METHOD_CALL,
                false,
                "MO_RESULT_ERROR_ILLEGAL_METHOD_CALL"
            },
            {
                MO_RESULT_ERROR_ILLEGAL_DELEGATE_ASSIGNMENT,
                E_ILLEGAL_DELEGATE_ASSIGNMENT,
                false,
                "MO_RESULT_ERROR_ILLEGAL_DELEGATE_ASSIGNMENT"
            },
        };

        for (ResultMapping const& Item : Mappings)
        {
            Check(
                Item.PortableValue ==
                static_cast<MO_RESULT>(Item.WindowsValue) &&
                static_cast<HRESULT>(Item.PortableValue) == Item.WindowsValue,
                Item.Name);
            Check(
                SUCCEEDED(static_cast<HRESULT>(Item.PortableValue)) ==
                Item.ExpectedSuccess &&
                FAILED(static_cast<HRESULT>(Item.PortableValue)) ==
                !Item.ExpectedSuccess,
                Item.Name);
        }

        std::printf(
            "MoMilePortableTypesResultConstantsTest passed.\n");
    }
}

MO_EXTERN_C MO_VOID MoMilePortableTypesTests()
{
    std::printf("Mile.Mobility.Portable.Types Tests\n\n");

    ::MoMilePortableTypesFundamentalConstantsTest();
    ::MoMilePortableTypesFixedIntegerConstantsTest();
    ::MoMilePortableTypesNativeIntegerConstantsTest();
    ::MoMilePortableTypesFloatingPointConstantsTest();
    ::MoMilePortableTypesCharacterConstantsTest();
    ::MoMilePortableTypesResultConstantsTest();

    std::printf("\nAll MoMilePortableTypes tests passed.\n");
}
