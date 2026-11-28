/*
 * PROJECT:    Mouri Internal Library Essentials
 * FILE:       Mile.Mobility.Utilities.FixedInteger.Tests.cpp
 * PURPOSE:    Implementation for Mile.Mobility.Utilities.FixedInteger Tests
 *
 * LICENSE:    The MIT License
 *
 * MAINTAINER: MouriNaruto (Kenji.Mouri@outlook.com)
 */

#include <Windows.h>

#include <Mile.Mobility.Utilities.FixedInteger.h>

#include <cstdio>
#include <cstdlib>
#include <source_location>
#include <string_view>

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
}

namespace
{
    template <typename UnsignedType>
    struct FixedIntegerTraits;

    template <>
    struct FixedIntegerTraits<MO_UINT8>
    {
        using SignedType = MO_INT8;
        static constexpr unsigned int Bits = 8u;
        static constexpr MO_UINT8 Sentinel = static_cast<MO_UINT8>(0xA5u);
    };

    template <>
    struct FixedIntegerTraits<MO_UINT16>
    {
        using SignedType = MO_INT16;
        static constexpr unsigned int Bits = 16u;
        static constexpr MO_UINT16 Sentinel = static_cast<MO_UINT16>(0xA5A5u);
    };

    template <>
    struct FixedIntegerTraits<MO_UINT32>
    {
        using SignedType = MO_INT32;
        static constexpr unsigned int Bits = 32u;
        static constexpr MO_UINT32 Sentinel =
            static_cast<MO_UINT32>(0xA5A5A5A5u);
    };

    template <>
    struct FixedIntegerTraits<MO_UINT64>
    {
        using SignedType = MO_INT64;
        static constexpr unsigned int Bits = 64u;
        static constexpr MO_UINT64 Sentinel =
            static_cast<MO_UINT64>(0xA5A5A5A5A5A5A5A5ull);
    };

    template <typename UnsignedType>
    constexpr UnsignedType NegativeOf(
        UnsignedType Magnitude)
    {
        return static_cast<UnsignedType>(
            static_cast<UnsignedType>(0) - Magnitude);
    }

    template <typename UnsignedType>
    constexpr UnsignedType UnsignedMaximumOf()
    {
        return static_cast<UnsignedType>(
            static_cast<UnsignedType>(0) - static_cast<UnsignedType>(1));
    }

    template <typename UnsignedType>
    constexpr UnsignedType SignBitOf()
    {
        return static_cast<UnsignedType>(
            static_cast<UnsignedType>(1) <<
            (FixedIntegerTraits<UnsignedType>::Bits - 1u));
    }

    template <typename UnsignedType>
    constexpr UnsignedType SignedMaximumOf()
    {
        return static_cast<UnsignedType>(
            SignBitOf<UnsignedType>() - static_cast<UnsignedType>(1));
    }

    template <typename UnsignedType>
    constexpr UnsignedType SignedMinimumOf()
    {
        return SignBitOf<UnsignedType>();
    }

    template <typename UnsignedType>
    constexpr MO_INT64 DecodeSignedNarrow(
        UnsignedType Value)
    {
        constexpr UnsignedType SignBit = SignBitOf<UnsignedType>();
        if ((Value & SignBit) == 0)
        {
            return static_cast<MO_INT64>(Value);
        }

        UnsignedType const Magnitude = NegativeOf(Value);
        return -static_cast<MO_INT64>(Magnitude);
    }

    template <typename UnsignedType>
    constexpr UnsignedType EncodeSignedNarrow(
        MO_INT64 Value)
    {
        if (Value >= 0)
        {
            return static_cast<UnsignedType>(static_cast<MO_UINT64>(Value));
        }

        MO_UINT64 const Magnitude = static_cast<MO_UINT64>(-Value);
        return NegativeOf(static_cast<UnsignedType>(Magnitude));
    }

    struct Unsigned128Parts
    {
        MO_UINT64 High;
        MO_UINT64 Low;
    };

    constexpr Unsigned128Parts MultiplyUnsigned64To128(
        MO_UINT64 Left,
        MO_UINT64 Right)
    {
        MO_UINT64 const LeftLow = Left & 0xFFFFFFFFull;
        MO_UINT64 const LeftHigh = Left >> 32;
        MO_UINT64 const RightLow = Right & 0xFFFFFFFFull;
        MO_UINT64 const RightHigh = Right >> 32;

        MO_UINT64 const Product0 = LeftLow * RightLow;
        MO_UINT64 const Product1 = LeftLow * RightHigh;
        MO_UINT64 const Product2 = LeftHigh * RightLow;
        MO_UINT64 const Product3 = LeftHigh * RightHigh;

        MO_UINT64 const Middle =
            (Product0 >> 32) +
            (Product1 & 0xFFFFFFFFull) +
            (Product2 & 0xFFFFFFFFull);

        Unsigned128Parts Result = {};
        Result.High =
            Product3 +
            (Product1 >> 32) +
            (Product2 >> 32) +
            (Middle >> 32);
        Result.Low = (Middle << 32) | (Product0 & 0xFFFFFFFFull);
        return Result;
    }

    struct SignedMagnitude64
    {
        bool Negative;
        MO_UINT64 Magnitude;
    };

    constexpr SignedMagnitude64 ToSignedMagnitude64(
        MO_UINT64 Bits)
    {
        constexpr MO_UINT64 SignBit = SignBitOf<MO_UINT64>();
        if ((Bits & SignBit) == 0)
        {
            return { false, Bits };
        }

        return { true, NegativeOf(Bits) };
    }

    MO_BOOL EncodeSignedMagnitude64(
        MO_UINT64* Result,
        bool Negative,
        Unsigned128Parts Magnitude)
    {
        if (Magnitude.High != 0)
        {
            return MO_FALSE;
        }

        if (Magnitude.Low == 0)
        {
            *Result = 0;
            return MO_TRUE;
        }

        if (!Negative)
        {
            if (Magnitude.Low > SignedMaximumOf<MO_UINT64>())
            {
                return MO_FALSE;
            }

            *Result = Magnitude.Low;
            return MO_TRUE;
        }

        if (Magnitude.Low > SignedMinimumOf<MO_UINT64>())
        {
            return MO_FALSE;
        }

        *Result = NegativeOf(Magnitude.Low);
        return MO_TRUE;
    }

    MO_BOOL CombineSignedMagnitudes64(
        MO_UINT64* Result,
        SignedMagnitude64 Left,
        SignedMagnitude64 Right)
    {
        if (Left.Negative == Right.Negative)
        {
            MO_UINT64 const SumLow = Left.Magnitude + Right.Magnitude;
            MO_UINT64 const Carry = (SumLow < Left.Magnitude) ? 1ull : 0ull;
            return EncodeSignedMagnitude64(
                Result,
                Left.Negative,
                { Carry, SumLow });
        }

        if (Left.Magnitude >= Right.Magnitude)
        {
            return EncodeSignedMagnitude64(
                Result,
                Left.Negative,
                { 0ull, Left.Magnitude - Right.Magnitude });
        }

        return EncodeSignedMagnitude64(
            Result,
            Right.Negative,
            { 0ull, Right.Magnitude - Left.Magnitude });
    }

    template <typename UnsignedType>
    MO_BOOL ReferenceCheckedAddition(
        UnsignedType* Result,
        MO_BOOL Signed,
        UnsignedType Left,
        UnsignedType Right)
    {
        if constexpr (sizeof(UnsignedType) < sizeof(MO_UINT64))
        {
            if (!Signed)
            {
                MO_UINT64 const Wide =
                    static_cast<MO_UINT64>(Left) +
                    static_cast<MO_UINT64>(Right);
                MO_UINT64 const Maximum =
                    static_cast<MO_UINT64>(UnsignedMaximumOf<UnsignedType>());
                if (Wide > Maximum)
                {
                    return MO_FALSE;
                }

                *Result = static_cast<UnsignedType>(Wide);
                return MO_TRUE;
            }

            MO_INT64 const Wide =
                DecodeSignedNarrow(Left) + DecodeSignedNarrow(Right);
            MO_INT64 const Minimum =
                -static_cast<MO_INT64>(SignBitOf<UnsignedType>());
            MO_INT64 const Maximum =
                static_cast<MO_INT64>(SignedMaximumOf<UnsignedType>());
            if (Wide < Minimum || Wide > Maximum)
            {
                return MO_FALSE;
            }

            *Result = EncodeSignedNarrow<UnsignedType>(Wide);
            return MO_TRUE;
        }
        else
        {
            if (!Signed)
            {
                MO_UINT64 const Sum = Left + Right;
                if (Sum < Left)
                {
                    return MO_FALSE;
                }

                *Result = Sum;
                return MO_TRUE;
            }

            return CombineSignedMagnitudes64(
                Result,
                ToSignedMagnitude64(Left),
                ToSignedMagnitude64(Right));
        }
    }

    template <typename UnsignedType>
    MO_BOOL ReferenceCheckedSubtraction(
        UnsignedType* Result,
        MO_BOOL Signed,
        UnsignedType Left,
        UnsignedType Right)
    {
        if constexpr (sizeof(UnsignedType) < sizeof(MO_UINT64))
        {
            if (!Signed)
            {
                if (Left < Right)
                {
                    return MO_FALSE;
                }

                *Result = static_cast<UnsignedType>(Left - Right);
                return MO_TRUE;
            }

            MO_INT64 const Wide =
                DecodeSignedNarrow(Left) - DecodeSignedNarrow(Right);
            MO_INT64 const Minimum =
                -static_cast<MO_INT64>(SignBitOf<UnsignedType>());
            MO_INT64 const Maximum =
                static_cast<MO_INT64>(SignedMaximumOf<UnsignedType>());
            if (Wide < Minimum || Wide > Maximum)
            {
                return MO_FALSE;
            }

            *Result = EncodeSignedNarrow<UnsignedType>(Wide);
            return MO_TRUE;
        }
        else
        {
            if (!Signed)
            {
                if (Left < Right)
                {
                    return MO_FALSE;
                }

                *Result = Left - Right;
                return MO_TRUE;
            }

            SignedMagnitude64 NegatedRight = ToSignedMagnitude64(Right);
            if (NegatedRight.Magnitude != 0)
            {
                NegatedRight.Negative = !NegatedRight.Negative;
            }

            return CombineSignedMagnitudes64(
                Result,
                ToSignedMagnitude64(Left),
                NegatedRight);
        }
    }

    template <typename UnsignedType>
    MO_BOOL ReferenceCheckedMultiplication(
        UnsignedType* Result,
        MO_BOOL Signed,
        UnsignedType Left,
        UnsignedType Right)
    {
        if constexpr (sizeof(UnsignedType) < sizeof(MO_UINT64))
        {
            if (!Signed)
            {
                MO_UINT64 const Wide =
                    static_cast<MO_UINT64>(Left) *
                    static_cast<MO_UINT64>(Right);
                MO_UINT64 const Maximum =
                    static_cast<MO_UINT64>(UnsignedMaximumOf<UnsignedType>());
                if (Wide > Maximum)
                {
                    return MO_FALSE;
                }

                *Result = static_cast<UnsignedType>(Wide);
                return MO_TRUE;
            }

            MO_INT64 const Wide =
                DecodeSignedNarrow(Left) * DecodeSignedNarrow(Right);
            MO_INT64 const Minimum =
                -static_cast<MO_INT64>(SignBitOf<UnsignedType>());
            MO_INT64 const Maximum =
                static_cast<MO_INT64>(SignedMaximumOf<UnsignedType>());
            if (Wide < Minimum || Wide > Maximum)
            {
                return MO_FALSE;
            }

            *Result = EncodeSignedNarrow<UnsignedType>(Wide);
            return MO_TRUE;
        }
        else
        {
            if (!Signed)
            {
                Unsigned128Parts const Product =
                    MultiplyUnsigned64To128(Left, Right);
                if (Product.High != 0)
                {
                    return MO_FALSE;
                }

                *Result = Product.Low;
                return MO_TRUE;
            }

            SignedMagnitude64 const SignedLeft = ToSignedMagnitude64(Left);
            SignedMagnitude64 const SignedRight = ToSignedMagnitude64(Right);
            Unsigned128Parts const Product = MultiplyUnsigned64To128(
                SignedLeft.Magnitude,
                SignedRight.Magnitude);
            bool const Negative =
                (SignedLeft.Negative != SignedRight.Negative);
            return EncodeSignedMagnitude64(Result, Negative, Product);
        }
    }

    template <typename UnsignedType>
    typename FixedIntegerTraits<UnsignedType>::SignedType
        ReferenceSequenceCompare(
            UnsignedType Left,
            UnsignedType Right)
    {
        using SignedType =
            typename FixedIntegerTraits<UnsignedType>::SignedType;
        constexpr UnsignedType HalfRange = SignBitOf<UnsignedType>();
        constexpr UnsignedType MaxPositive = SignedMaximumOf<UnsignedType>();

        UnsignedType const Difference =
            static_cast<UnsignedType>(Left - Right);

        if (Difference <= MaxPositive)
        {
            return static_cast<SignedType>(Difference);
        }

        if (Difference == HalfRange)
        {
            return static_cast<SignedType>(
                -static_cast<SignedType>(MaxPositive) -
                static_cast<SignedType>(1));
        }

        UnsignedType const Magnitude = NegativeOf(Difference);
        return static_cast<SignedType>(-static_cast<SignedType>(Magnitude));
    }

    constexpr MO_BOOL SignedModes[] =
    {
        MO_FALSE,
        MO_TRUE,
    };

    template <typename UnsignedType>
    struct FixedIntegerSamples;

    template <>
    struct FixedIntegerSamples<MO_UINT16>
    {
        static constexpr MO_UINT16 Values[] =
        {
            0u,
            1u,
            2u,
            3u,
            7u,
            127u,
            128u,
            180u,
            181u,
            182u,
            255u,
            256u,
            257u,
            2767u,
            2768u,
            16383u,
            16384u,
            16385u,
            30000u,
            32766u,
            32767u,
            32768u,
            32769u,
            65533u,
            65534u,
            65535u,
            NegativeOf<MO_UINT16>(1u),
            NegativeOf<MO_UINT16>(2u),
            NegativeOf<MO_UINT16>(128u),
            NegativeOf<MO_UINT16>(181u),
            NegativeOf<MO_UINT16>(182u),
            NegativeOf<MO_UINT16>(255u),
            NegativeOf<MO_UINT16>(256u),
            NegativeOf<MO_UINT16>(2767u),
            NegativeOf<MO_UINT16>(2768u),
            NegativeOf<MO_UINT16>(16384u),
            NegativeOf<MO_UINT16>(16385u),
            NegativeOf<MO_UINT16>(32767u),
        };
    };

    template <>
    struct FixedIntegerSamples<MO_UINT32>
    {
        static constexpr MO_UINT32 Values[] =
        {
            0u,
            1u,
            2u,
            3u,
            7u,
            255u,
            256u,
            32767u,
            32768u,
            46340u,
            46341u,
            65535u,
            65536u,
            65537u,
            147483647u,
            147483648u,
            (1u << 30) - 1u,
            (1u << 30),
            (1u << 30) + 1u,
            2000000000u,
            0x7FFFFFFEu,
            0x7FFFFFFFu,
            0x80000000u,
            0x80000001u,
            0xFFFFFFFDu,
            0xFFFFFFFEu,
            0xFFFFFFFFu,
            NegativeOf<MO_UINT32>(1u),
            NegativeOf<MO_UINT32>(2u),
            NegativeOf<MO_UINT32>(32768u),
            NegativeOf<MO_UINT32>(46340u),
            NegativeOf<MO_UINT32>(46341u),
            NegativeOf<MO_UINT32>(65535u),
            NegativeOf<MO_UINT32>(65536u),
            NegativeOf<MO_UINT32>(147483647u),
            NegativeOf<MO_UINT32>(147483648u),
            NegativeOf<MO_UINT32>(1u << 30),
            NegativeOf<MO_UINT32>((1u << 30) + 1u),
            NegativeOf<MO_UINT32>(0x7FFFFFFFu),
        };
    };

    template <>
    struct FixedIntegerSamples<MO_UINT64>
    {
        static constexpr MO_UINT64 Values[] =
        {
            0ull,
            1ull,
            2ull,
            3ull,
            7ull,
            255ull,
            65535ull,
            0xFFFFFFFFull,
            0x100000000ull,
            0x100000001ull,
            (1ull << 31),
            3037000499ull,
            3037000500ull,
            223372036854775807ull,
            223372036854775808ull,
            (1ull << 62) - 1ull,
            (1ull << 62),
            (1ull << 62) + 1ull,
            9000000000000000000ull,
            0x7FFFFFFFFFFFFFFEull,
            0x7FFFFFFFFFFFFFFFull,
            0x8000000000000000ull,
            0x8000000000000001ull,
            0xFFFFFFFFFFFFFFFDull,
            0xFFFFFFFFFFFFFFFEull,
            0xFFFFFFFFFFFFFFFFull,
            NegativeOf<MO_UINT64>(1ull),
            NegativeOf<MO_UINT64>(2ull),
            NegativeOf<MO_UINT64>(1ull << 31),
            NegativeOf<MO_UINT64>(1ull << 32),
            NegativeOf<MO_UINT64>(3037000499ull),
            NegativeOf<MO_UINT64>(3037000500ull),
            NegativeOf<MO_UINT64>(223372036854775807ull),
            NegativeOf<MO_UINT64>(223372036854775808ull),
            NegativeOf<MO_UINT64>(1ull << 62),
            NegativeOf<MO_UINT64>((1ull << 62) + 1ull),
            NegativeOf<MO_UINT64>(0x7FFFFFFFFFFFFFFFull),
        };
    };
}

namespace
{
    void MoMileFixedIntegerCheckedAddition8Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT8 Left,
            MO_UINT8 Right,
            MO_BOOL Expected,
            MO_UINT8 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT8 const Sentinel = FixedIntegerTraits<MO_UINT8>::Sentinel;
            MO_UINT8 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedAddition8(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT8 Magnitude) -> MO_UINT8
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT8 const U8Maximum = UnsignedMaximumOf<MO_UINT8>();
        MO_UINT8 const S8Maximum = SignedMaximumOf<MO_UINT8>();
        MO_UINT8 const S8Minimum = SignedMinimumOf<MO_UINT8>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition8(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition8(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            U8Maximum,
            0,
            MO_TRUE,
            U8Maximum,
            "unsigned 8-bit accepts maximum + 0");
        Test(
            MO_FALSE,
            U8Maximum,
            1,
            MO_FALSE,
            0,
            "unsigned 8-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S8Maximum,
            1,
            MO_FALSE,
            0,
            "signed 8-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S8Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 8-bit rejects minimum + -1");
        Test(
            MO_TRUE,
            S8Minimum,
            S8Maximum,
            MO_TRUE,
            Negative(1),
            "signed 8-bit accepts minimum + maximum");

        for (MO_BOOL Signed : SignedModes)
        {
            for (unsigned int Left = 0; Left < 256u; ++Left)
            {
                for (unsigned int Right = 0; Right < 256u; ++Right)
                {
                    MO_UINT8 const LeftValue = static_cast<MO_UINT8>(Left);
                    MO_UINT8 const RightValue = static_cast<MO_UINT8>(Right);
                    MO_UINT8 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedAddition(
                        &ExpectedResult,
                        Signed,
                        LeftValue,
                        RightValue);

                    Test(
                        Signed,
                        LeftValue,
                        RightValue,
                        Expected,
                        ExpectedResult,
                        "exhaustive 8-bit checked addition mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedAddition8Test passed.\n");
    }

    void MoMileFixedIntegerCheckedSubtraction8Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT8 Left,
            MO_UINT8 Right,
            MO_BOOL Expected,
            MO_UINT8 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT8 const Sentinel = FixedIntegerTraits<MO_UINT8>::Sentinel;
            MO_UINT8 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedSubtraction8(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT8 Magnitude) -> MO_UINT8
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT8 const U8Maximum = UnsignedMaximumOf<MO_UINT8>();
        MO_UINT8 const S8Maximum = SignedMaximumOf<MO_UINT8>();
        MO_UINT8 const S8Minimum = SignedMinimumOf<MO_UINT8>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction8(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction8(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            0,
            1,
            MO_FALSE,
            0,
            "unsigned 8-bit rejects 0 - 1");
        Test(
            MO_FALSE,
            U8Maximum,
            U8Maximum,
            MO_TRUE,
            0,
            "unsigned 8-bit accepts maximum - maximum");
        Test(
            MO_TRUE,
            S8Maximum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 8-bit rejects maximum - -1");
        Test(
            MO_TRUE,
            S8Minimum,
            1,
            MO_FALSE,
            0,
            "signed 8-bit rejects minimum - 1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (unsigned int Left = 0; Left < 256u; ++Left)
            {
                for (unsigned int Right = 0; Right < 256u; ++Right)
                {
                    MO_UINT8 const LeftValue = static_cast<MO_UINT8>(Left);
                    MO_UINT8 const RightValue = static_cast<MO_UINT8>(Right);
                    MO_UINT8 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedSubtraction(
                        &ExpectedResult,
                        Signed,
                        LeftValue,
                        RightValue);

                    Test(
                        Signed,
                        LeftValue,
                        RightValue,
                        Expected,
                        ExpectedResult,
                        "exhaustive 8-bit checked subtraction mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedSubtraction8Test passed.\n");
    }

    void MoMileFixedIntegerCheckedMultiplication8Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT8 Left,
            MO_UINT8 Right,
            MO_BOOL Expected,
            MO_UINT8 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT8 const Sentinel = FixedIntegerTraits<MO_UINT8>::Sentinel;
            MO_UINT8 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedMultiplication8(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT8 Magnitude) -> MO_UINT8
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT8 const U8Maximum = UnsignedMaximumOf<MO_UINT8>();
        MO_UINT8 const S8Maximum = SignedMaximumOf<MO_UINT8>();
        MO_UINT8 const S8Minimum = SignedMinimumOf<MO_UINT8>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication8(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication8(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            15,
            17,
            MO_TRUE,
            U8Maximum,
            "unsigned 8-bit accepts 15 * 17");
        Test(
            MO_FALSE,
            16,
            16,
            MO_FALSE,
            0,
            "unsigned 8-bit rejects 16 * 16");
        Test(
            MO_TRUE,
            S8Maximum,
            1,
            MO_TRUE,
            S8Maximum,
            "signed 8-bit accepts maximum * 1");
        Test(
            MO_TRUE,
            S8Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 8-bit rejects minimum * -1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (unsigned int Left = 0; Left < 256u; ++Left)
            {
                for (unsigned int Right = 0; Right < 256u; ++Right)
                {
                    MO_UINT8 const LeftValue = static_cast<MO_UINT8>(Left);
                    MO_UINT8 const RightValue = static_cast<MO_UINT8>(Right);
                    MO_UINT8 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedMultiplication(
                        &ExpectedResult,
                        Signed,
                        LeftValue,
                        RightValue);

                    Test(
                        Signed,
                        LeftValue,
                        RightValue,
                        Expected,
                        ExpectedResult,
                        "exhaustive 8-bit checked multiplication mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedMultiplication8Test passed.\n");
    }

    void MoMileFixedIntegerCheckedAddition16Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT16 Left,
            MO_UINT16 Right,
            MO_BOOL Expected,
            MO_UINT16 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT16 const Sentinel = FixedIntegerTraits<MO_UINT16>::Sentinel;
            MO_UINT16 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedAddition16(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT16 Magnitude) -> MO_UINT16
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT16 const U16Maximum = UnsignedMaximumOf<MO_UINT16>();
        MO_UINT16 const S16Maximum = SignedMaximumOf<MO_UINT16>();
        MO_UINT16 const S16Minimum = SignedMinimumOf<MO_UINT16>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition16(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition16(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            U16Maximum,
            0,
            MO_TRUE,
            U16Maximum,
            "unsigned 16-bit accepts maximum + 0");
        Test(
            MO_FALSE,
            U16Maximum,
            1,
            MO_FALSE,
            0,
            "unsigned 16-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S16Maximum,
            1,
            MO_FALSE,
            0,
            "signed 16-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S16Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 16-bit rejects minimum + -1");
        Test(
            MO_TRUE,
            S16Minimum,
            S16Maximum,
            MO_TRUE,
            Negative(1),
            "signed 16-bit accepts minimum + maximum");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT16 Left : FixedIntegerSamples<MO_UINT16>::Values)
            {
                for (MO_UINT16 Right : FixedIntegerSamples<MO_UINT16>::Values)
                {
                    MO_UINT16 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedAddition(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 16-bit checked addition mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedAddition16Test passed.\n");
    }

    void MoMileFixedIntegerCheckedSubtraction16Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT16 Left,
            MO_UINT16 Right,
            MO_BOOL Expected,
            MO_UINT16 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT16 const Sentinel = FixedIntegerTraits<MO_UINT16>::Sentinel;
            MO_UINT16 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedSubtraction16(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT16 Magnitude) -> MO_UINT16
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT16 const U16Maximum = UnsignedMaximumOf<MO_UINT16>();
        MO_UINT16 const S16Maximum = SignedMaximumOf<MO_UINT16>();
        MO_UINT16 const S16Minimum = SignedMinimumOf<MO_UINT16>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction16(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction16(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            0,
            1,
            MO_FALSE,
            0,
            "unsigned 16-bit rejects 0 - 1");
        Test(
            MO_FALSE,
            U16Maximum,
            U16Maximum,
            MO_TRUE,
            0,
            "unsigned 16-bit accepts maximum - maximum");
        Test(
            MO_TRUE,
            S16Maximum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 16-bit rejects maximum - -1");
        Test(
            MO_TRUE,
            S16Minimum,
            1,
            MO_FALSE,
            0,
            "signed 16-bit rejects minimum - 1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT16 Left : FixedIntegerSamples<MO_UINT16>::Values)
            {
                for (MO_UINT16 Right : FixedIntegerSamples<MO_UINT16>::Values)
                {
                    MO_UINT16 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedSubtraction(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 16-bit checked subtraction mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedSubtraction16Test passed.\n");
    }

    void MoMileFixedIntegerCheckedMultiplication16Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT16 Left,
            MO_UINT16 Right,
            MO_BOOL Expected,
            MO_UINT16 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT16 const Sentinel = FixedIntegerTraits<MO_UINT16>::Sentinel;
            MO_UINT16 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedMultiplication16(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT16 Magnitude) -> MO_UINT16
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT16 const U16Maximum = UnsignedMaximumOf<MO_UINT16>();
        MO_UINT16 const S16Minimum = SignedMinimumOf<MO_UINT16>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication16(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication16(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            255,
            257,
            MO_TRUE,
            U16Maximum,
            "unsigned 16-bit accepts 255 * 257");
        Test(
            MO_FALSE,
            256,
            256,
            MO_FALSE,
            0,
            "unsigned 16-bit rejects 256 * 256");
        Test(
            MO_TRUE,
            181,
            181,
            MO_TRUE,
            32761,
            "signed 16-bit accepts 181 * 181");
        Test(
            MO_TRUE,
            182,
            181,
            MO_FALSE,
            0,
            "signed 16-bit rejects 182 * 181");
        Test(
            MO_TRUE,
            S16Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 16-bit rejects minimum * -1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT16 Left : FixedIntegerSamples<MO_UINT16>::Values)
            {
                for (MO_UINT16 Right : FixedIntegerSamples<MO_UINT16>::Values)
                {
                    MO_UINT16 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedMultiplication(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 16-bit checked multiplication mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedMultiplication16Test passed.\n");
    }

    void MoMileFixedIntegerCheckedAddition32Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT32 Left,
            MO_UINT32 Right,
            MO_BOOL Expected,
            MO_UINT32 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT32 const Sentinel = FixedIntegerTraits<MO_UINT32>::Sentinel;
            MO_UINT32 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedAddition32(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT32 Magnitude) -> MO_UINT32
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT32 const U32Maximum = UnsignedMaximumOf<MO_UINT32>();
        MO_UINT32 const S32Maximum = SignedMaximumOf<MO_UINT32>();
        MO_UINT32 const S32Minimum = SignedMinimumOf<MO_UINT32>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition32(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition32(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            U32Maximum,
            0,
            MO_TRUE,
            U32Maximum,
            "unsigned 32-bit accepts maximum + 0");
        Test(
            MO_FALSE,
            U32Maximum,
            1,
            MO_FALSE,
            0,
            "unsigned 32-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S32Maximum,
            1,
            MO_FALSE,
            0,
            "signed 32-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S32Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 32-bit rejects minimum + -1");
        Test(
            MO_TRUE,
            S32Minimum,
            S32Maximum,
            MO_TRUE,
            Negative(1),
            "signed 32-bit accepts minimum + maximum");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT32 Left : FixedIntegerSamples<MO_UINT32>::Values)
            {
                for (MO_UINT32 Right : FixedIntegerSamples<MO_UINT32>::Values)
                {
                    MO_UINT32 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedAddition(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 32-bit checked addition mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedAddition32Test passed.\n");
    }

    void MoMileFixedIntegerCheckedSubtraction32Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT32 Left,
            MO_UINT32 Right,
            MO_BOOL Expected,
            MO_UINT32 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT32 const Sentinel = FixedIntegerTraits<MO_UINT32>::Sentinel;
            MO_UINT32 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedSubtraction32(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT32 Magnitude) -> MO_UINT32
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT32 const U32Maximum = UnsignedMaximumOf<MO_UINT32>();
        MO_UINT32 const S32Maximum = SignedMaximumOf<MO_UINT32>();
        MO_UINT32 const S32Minimum = SignedMinimumOf<MO_UINT32>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction32(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction32(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            0,
            1,
            MO_FALSE,
            0,
            "unsigned 32-bit rejects 0 - 1");
        Test(
            MO_FALSE,
            U32Maximum,
            U32Maximum,
            MO_TRUE,
            0,
            "unsigned 32-bit accepts maximum - maximum");
        Test(
            MO_TRUE,
            S32Maximum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 32-bit rejects maximum - -1");
        Test(
            MO_TRUE,
            S32Minimum,
            1,
            MO_FALSE,
            0,
            "signed 32-bit rejects minimum - 1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT32 Left : FixedIntegerSamples<MO_UINT32>::Values)
            {
                for (MO_UINT32 Right : FixedIntegerSamples<MO_UINT32>::Values)
                {
                    MO_UINT32 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedSubtraction(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 32-bit checked subtraction mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedSubtraction32Test passed.\n");
    }

    void MoMileFixedIntegerCheckedMultiplication32Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT32 Left,
            MO_UINT32 Right,
            MO_BOOL Expected,
            MO_UINT32 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT32 const Sentinel = FixedIntegerTraits<MO_UINT32>::Sentinel;
            MO_UINT32 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedMultiplication32(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT32 Magnitude) -> MO_UINT32
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT32 const U32Maximum = UnsignedMaximumOf<MO_UINT32>();
        MO_UINT32 const S32Minimum = SignedMinimumOf<MO_UINT32>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication32(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication32(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            65535u,
            65537u,
            MO_TRUE,
            U32Maximum,
            "unsigned 32-bit accepts 65535 * 65537");
        Test(
            MO_FALSE,
            65536u,
            65536u,
            MO_FALSE,
            0,
            "unsigned 32-bit rejects 65536 * 65536");
        Test(
            MO_TRUE,
            46340u,
            46340u,
            MO_TRUE,
            2147395600u,
            "signed 32-bit accepts 46340 * 46340");
        Test(
            MO_TRUE,
            46341u,
            46341u,
            MO_FALSE,
            0,
            "signed 32-bit rejects 46341 * 46341");
        Test(
            MO_TRUE,
            S32Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 32-bit rejects minimum * -1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT32 Left : FixedIntegerSamples<MO_UINT32>::Values)
            {
                for (MO_UINT32 Right : FixedIntegerSamples<MO_UINT32>::Values)
                {
                    MO_UINT32 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedMultiplication(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 32-bit checked multiplication mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedMultiplication32Test passed.\n");
    }

    void MoMileFixedIntegerCheckedAddition64Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT64 Left,
            MO_UINT64 Right,
            MO_BOOL Expected,
            MO_UINT64 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT64 const Sentinel = FixedIntegerTraits<MO_UINT64>::Sentinel;
            MO_UINT64 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedAddition64(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT64 Magnitude) -> MO_UINT64
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT64 const U64Maximum = UnsignedMaximumOf<MO_UINT64>();
        MO_UINT64 const S64Maximum = SignedMaximumOf<MO_UINT64>();
        MO_UINT64 const S64Minimum = SignedMinimumOf<MO_UINT64>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition64(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition64(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            U64Maximum,
            0,
            MO_TRUE,
            U64Maximum,
            "unsigned 64-bit accepts maximum + 0");
        Test(
            MO_FALSE,
            U64Maximum,
            1,
            MO_FALSE,
            0,
            "unsigned 64-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S64Maximum,
            1,
            MO_FALSE,
            0,
            "signed 64-bit rejects maximum + 1");
        Test(
            MO_TRUE,
            S64Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 64-bit rejects minimum + -1");
        Test(
            MO_TRUE,
            S64Minimum,
            S64Maximum,
            MO_TRUE,
            Negative(1),
            "signed 64-bit accepts minimum + maximum");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT64 Left : FixedIntegerSamples<MO_UINT64>::Values)
            {
                for (MO_UINT64 Right : FixedIntegerSamples<MO_UINT64>::Values)
                {
                    MO_UINT64 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedAddition(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 64-bit checked addition mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedAddition64Test passed.\n");
    }

    void MoMileFixedIntegerCheckedSubtraction64Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT64 Left,
            MO_UINT64 Right,
            MO_BOOL Expected,
            MO_UINT64 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT64 const Sentinel = FixedIntegerTraits<MO_UINT64>::Sentinel;
            MO_UINT64 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedSubtraction64(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT64 Magnitude) -> MO_UINT64
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT64 const U64Maximum = UnsignedMaximumOf<MO_UINT64>();
        MO_UINT64 const S64Maximum = SignedMaximumOf<MO_UINT64>();
        MO_UINT64 const S64Minimum = SignedMinimumOf<MO_UINT64>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction64(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction64(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            0,
            1,
            MO_FALSE,
            0,
            "unsigned 64-bit rejects 0 - 1");
        Test(
            MO_FALSE,
            U64Maximum,
            U64Maximum,
            MO_TRUE,
            0,
            "unsigned 64-bit accepts maximum - maximum");
        Test(
            MO_TRUE,
            S64Maximum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 64-bit rejects maximum - -1");
        Test(
            MO_TRUE,
            S64Minimum,
            1,
            MO_FALSE,
            0,
            "signed 64-bit rejects minimum - 1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT64 Left : FixedIntegerSamples<MO_UINT64>::Values)
            {
                for (MO_UINT64 Right : FixedIntegerSamples<MO_UINT64>::Values)
                {
                    MO_UINT64 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedSubtraction(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 64-bit checked subtraction mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedSubtraction64Test passed.\n");
    }

    void MoMileFixedIntegerCheckedMultiplication64Test()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINT64 Left,
            MO_UINT64 Right,
            MO_BOOL Expected,
            MO_UINT64 ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINT64 const Sentinel = FixedIntegerTraits<MO_UINT64>::Sentinel;
            MO_UINT64 Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedMultiplication64(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        auto Negative = [](MO_UINT64 Magnitude) -> MO_UINT64
        {
            return NegativeOf(Magnitude);
        };

        MO_UINT64 const U64Maximum = UnsignedMaximumOf<MO_UINT64>();
        MO_UINT64 const S64Minimum = SignedMinimumOf<MO_UINT64>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication64(
                nullptr,
                MO_FALSE,
                0,
                0),
            "null Result is invalid (unsigned)");
        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication64(
                nullptr,
                MO_TRUE,
                0,
                0),
            "null Result is invalid (signed)");

        Test(
            MO_FALSE,
            (static_cast<MO_UINT64>(1) << 32) - 1,
            (static_cast<MO_UINT64>(1) << 32) + 1,
            MO_TRUE,
            U64Maximum,
            "unsigned 64-bit accepts (2^32 - 1) * (2^32 + 1)");
        Test(
            MO_FALSE,
            static_cast<MO_UINT64>(1) << 32,
            static_cast<MO_UINT64>(1) << 32,
            MO_FALSE,
            0,
            "unsigned 64-bit rejects 2^32 * 2^32");
        Test(
            MO_TRUE,
            3037000499ull,
            3037000499ull,
            MO_TRUE,
            9223372030926249001ull,
            "signed 64-bit accepts 3037000499 * 3037000499");
        Test(
            MO_TRUE,
            3037000500ull,
            3037000500ull,
            MO_FALSE,
            0,
            "signed 64-bit rejects 3037000500 * 3037000500");
        Test(
            MO_TRUE,
            S64Minimum,
            Negative(1),
            MO_FALSE,
            0,
            "signed 64-bit rejects minimum * -1");

        for (MO_BOOL Signed : SignedModes)
        {
            for (MO_UINT64 Left : FixedIntegerSamples<MO_UINT64>::Values)
            {
                for (MO_UINT64 Right : FixedIntegerSamples<MO_UINT64>::Values)
                {
                    MO_UINT64 ExpectedResult = 0;
                    MO_BOOL const Expected = ReferenceCheckedMultiplication(
                        &ExpectedResult,
                        Signed,
                        Left,
                        Right);

                    Test(
                        Signed,
                        Left,
                        Right,
                        Expected,
                        ExpectedResult,
                        "sampled 64-bit checked multiplication mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedMultiplication64Test passed.\n");
    }

    void MoMileFixedIntegerCheckedAdditionTest()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINTN Left,
            MO_UINTN Right,
            MO_BOOL Expected,
            MO_UINTN ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINTN const Sentinel = FixedIntegerTraits<MO_UINTN>::Sentinel;
            MO_UINTN Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedAddition(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        MO_UINTN const UnsignedMaximum = UnsignedMaximumOf<MO_UINTN>();
        MO_UINTN const SignedMaximum = SignedMaximumOf<MO_UINTN>();
        MO_UINTN const SignedMinimum = SignedMinimumOf<MO_UINTN>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedAddition(
                nullptr,
                MO_FALSE,
                0,
                0),
            "native-width addition rejects null Result");

        Test(
            MO_FALSE,
            1,
            2,
            MO_TRUE,
            3,
            "native-width unsigned addition accepts 1 + 2");
        Test(
            MO_FALSE,
            UnsignedMaximum,
            1,
            MO_FALSE,
            0,
            "native-width unsigned addition rejects maximum + 1");
        Test(
            MO_TRUE,
            NegativeOf<MO_UINTN>(1),
            1,
            MO_TRUE,
            0,
            "native-width signed addition accepts -1 + 1");
        Test(
            MO_TRUE,
            SignedMaximum,
            1,
            MO_FALSE,
            0,
            "native-width signed addition rejects maximum + 1");
        Test(
            MO_TRUE,
            SignedMinimum,
            NegativeOf<MO_UINTN>(1),
            MO_FALSE,
            0,
            "native-width signed addition rejects minimum + -1");

        for (MO_BOOL Signed : SignedModes)
        {
            if constexpr (sizeof(MO_UINTN) == 1)
            {
                for (unsigned int Left = 0; Left < 256u; ++Left)
                {
                    for (unsigned int Right = 0; Right < 256u; ++Right)
                    {
                        MO_UINTN const LeftValue =
                            static_cast<MO_UINTN>(Left);
                        MO_UINTN const RightValue =
                            static_cast<MO_UINTN>(Right);
                        MO_UINTN ExpectedResult = 0;
                        MO_BOOL const Expected = ReferenceCheckedAddition(
                            &ExpectedResult,
                            Signed,
                            LeftValue,
                            RightValue);

                        Test(
                            Signed,
                            LeftValue,
                            RightValue,
                            Expected,
                            ExpectedResult,
                            "native-width checked addition mismatch");
                    }
                }
            }
            else
            {
                for (MO_UINTN Left : FixedIntegerSamples<MO_UINTN>::Values)
                {
                    for (MO_UINTN Right :
                    FixedIntegerSamples<MO_UINTN>::Values)
                    {
                        MO_UINTN ExpectedResult = 0;
                        MO_BOOL const Expected = ReferenceCheckedAddition(
                            &ExpectedResult,
                            Signed,
                            Left,
                            Right);

                        Test(
                            Signed,
                            Left,
                            Right,
                            Expected,
                            ExpectedResult,
                            "native-width checked addition mismatch");
                    }
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedAdditionTest passed.\n");
    }

    void MoMileFixedIntegerCheckedSubtractionTest()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINTN Left,
            MO_UINTN Right,
            MO_BOOL Expected,
            MO_UINTN ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINTN const Sentinel = FixedIntegerTraits<MO_UINTN>::Sentinel;
            MO_UINTN Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedSubtraction(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        MO_UINTN const SignedMaximum = SignedMaximumOf<MO_UINTN>();
        MO_UINTN const SignedMinimum = SignedMinimumOf<MO_UINTN>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedSubtraction(
                nullptr,
                MO_FALSE,
                0,
                0),
            "native-width subtraction rejects null Result");

        Test(
            MO_FALSE,
            3,
            2,
            MO_TRUE,
            1,
            "native-width unsigned subtraction accepts 3 - 2");
        Test(
            MO_FALSE,
            0,
            1,
            MO_FALSE,
            0,
            "native-width unsigned subtraction rejects 0 - 1");
        Test(
            MO_TRUE,
            NegativeOf<MO_UINTN>(1),
            NegativeOf<MO_UINTN>(1),
            MO_TRUE,
            0,
            "native-width signed subtraction accepts -1 - -1");
        Test(
            MO_TRUE,
            SignedMinimum,
            1,
            MO_FALSE,
            0,
            "native-width signed subtraction rejects minimum - 1");
        Test(
            MO_TRUE,
            SignedMaximum,
            NegativeOf<MO_UINTN>(1),
            MO_FALSE,
            0,
            "native-width signed subtraction rejects maximum - -1");

        for (MO_BOOL Signed : SignedModes)
        {
            if constexpr (sizeof(MO_UINTN) == 1)
            {
                for (unsigned int Left = 0; Left < 256u; ++Left)
                {
                    for (unsigned int Right = 0; Right < 256u; ++Right)
                    {
                        MO_UINTN const LeftValue =
                            static_cast<MO_UINTN>(Left);
                        MO_UINTN const RightValue =
                            static_cast<MO_UINTN>(Right);
                        MO_UINTN ExpectedResult = 0;
                        MO_BOOL const Expected = ReferenceCheckedSubtraction(
                            &ExpectedResult,
                            Signed,
                            LeftValue,
                            RightValue);

                        Test(
                            Signed,
                            LeftValue,
                            RightValue,
                            Expected,
                            ExpectedResult,
                            "native-width checked subtraction mismatch");
                    }
                }
            }
            else
            {
                for (MO_UINTN Left : FixedIntegerSamples<MO_UINTN>::Values)
                {
                    for (MO_UINTN Right :
                    FixedIntegerSamples<MO_UINTN>::Values)
                    {
                        MO_UINTN ExpectedResult = 0;
                        MO_BOOL const Expected = ReferenceCheckedSubtraction(
                            &ExpectedResult,
                            Signed,
                            Left,
                            Right);

                        Test(
                            Signed,
                            Left,
                            Right,
                            Expected,
                            ExpectedResult,
                            "native-width checked subtraction mismatch");
                    }
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedSubtractionTest passed.\n");
    }

    void MoMileFixedIntegerCheckedMultiplicationTest()
    {
        auto Test = [](
            MO_BOOL Signed,
            MO_UINTN Left,
            MO_UINTN Right,
            MO_BOOL Expected,
            MO_UINTN ExpectedResult,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_UINTN const Sentinel = FixedIntegerTraits<MO_UINTN>::Sentinel;
            MO_UINTN Result = Sentinel;

            MO_BOOL Actual = ::MoMileFixedIntegerCheckedMultiplication(
                &Result,
                Signed,
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            if (Expected)
            {
                ::Check(ExpectedResult == Result, Message, Location);
            }
            else
            {
                ::Check(Sentinel == Result, Message, Location);
            }
        };

        MO_UINTN const UnsignedMaximum = UnsignedMaximumOf<MO_UINTN>();
        MO_UINTN const SignedMinimum = SignedMinimumOf<MO_UINTN>();

        ::Check(
            MO_FALSE == ::MoMileFixedIntegerCheckedMultiplication(
                nullptr,
                MO_FALSE,
                0,
                0),
            "native-width multiplication rejects null Result");

        Test(
            MO_FALSE,
            3,
            7,
            MO_TRUE,
            21,
            "native-width unsigned multiplication accepts 3 * 7");
        Test(
            MO_FALSE,
            UnsignedMaximum,
            2,
            MO_FALSE,
            0,
            "native-width unsigned multiplication rejects maximum * 2");
        Test(
            MO_TRUE,
            NegativeOf<MO_UINTN>(1),
            1,
            MO_TRUE,
            NegativeOf<MO_UINTN>(1),
            "native-width signed multiplication accepts -1 * 1");
        Test(
            MO_TRUE,
            SignedMinimum,
            NegativeOf<MO_UINTN>(1),
            MO_FALSE,
            0,
            "native-width signed multiplication rejects minimum * -1");

        for (MO_BOOL Signed : SignedModes)
        {
            if constexpr (sizeof(MO_UINTN) == 1)
            {
                for (unsigned int Left = 0; Left < 256u; ++Left)
                {
                    for (unsigned int Right = 0; Right < 256u; ++Right)
                    {
                        MO_UINTN const LeftValue =
                            static_cast<MO_UINTN>(Left);
                        MO_UINTN const RightValue =
                            static_cast<MO_UINTN>(Right);
                        MO_UINTN ExpectedResult = 0;
                        MO_BOOL const Expected =
                            ReferenceCheckedMultiplication(
                                &ExpectedResult,
                                Signed,
                                LeftValue,
                                RightValue);

                        Test(
                            Signed,
                            LeftValue,
                            RightValue,
                            Expected,
                            ExpectedResult,
                            "native-width checked multiplication mismatch");
                    }
                }
            }
            else
            {
                for (MO_UINTN Left : FixedIntegerSamples<MO_UINTN>::Values)
                {
                    for (MO_UINTN Right :
                    FixedIntegerSamples<MO_UINTN>::Values)
                    {
                        MO_UINTN ExpectedResult = 0;
                        MO_BOOL const Expected =
                            ReferenceCheckedMultiplication(
                                &ExpectedResult,
                                Signed,
                                Left,
                                Right);

                        Test(
                            Signed,
                            Left,
                            Right,
                            Expected,
                            ExpectedResult,
                            "native-width checked multiplication mismatch");
                    }
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerCheckedMultiplicationTest passed.\n");
    }

    void MoMileFixedIntegerReadWrite8Test()
    {
        for (unsigned int Value = 0; Value < 256u; ++Value)
        {
            MO_UINT8 Buffer[3] =
            {
                static_cast<MO_UINT8>(0xC3u),
                static_cast<MO_UINT8>(0xA5u),
                static_cast<MO_UINT8>(0x3Cu)
            };

            ::MoMileFixedIntegerWrite8(
                Buffer + 1,
                static_cast<MO_UINT8>(Value));

            ::Check(
                static_cast<MO_UINT8>(0xC3u) == Buffer[0],
                "Write8 preserves leading guard byte");
            ::Check(
                static_cast<MO_UINT8>(Value) == Buffer[1],
                "Write8 writes target byte");
            ::Check(
                static_cast<MO_UINT8>(0x3Cu) == Buffer[2],
                "Write8 preserves trailing guard byte");
            ::Check(
                static_cast<MO_UINT8>(Value) ==
                ::MoMileFixedIntegerRead8(Buffer + 1),
                "Read8 reads written byte");
        }

        std::printf(
            "MoMileFixedIntegerReadWrite8Test passed.\n");
    }

    void MoMileFixedIntegerReadWrite16Test()
    {
        auto Verify = [](
            MO_UINT16 Value,
            MO_UINT8 HighByte,
            MO_UINT8 LowByte,
            std::source_location const& Location =
            std::source_location::current())
        {
            for (unsigned int Offset = 1u; Offset <= 4u; ++Offset)
            {
                MO_UINT8 Buffer[8] = {};
                for (MO_UINT8& Byte : Buffer)
                {
                    Byte = static_cast<MO_UINT8>(0xA5u);
                }

                ::MoMileFixedIntegerWriteBigEndian16(Buffer + Offset, Value);
                ::Check(
                    static_cast<MO_UINT8>(0xA5u) == Buffer[Offset - 1u],
                    "WriteBigEndian16 leading guard",
                    Location);
                ::Check(
                    HighByte == Buffer[Offset + 0u],
                    "WriteBigEndian16 byte 0",
                    Location);
                ::Check(
                    LowByte == Buffer[Offset + 1u],
                    "WriteBigEndian16 byte 1",
                    Location);
                ::Check(
                    static_cast<MO_UINT8>(0xA5u) == Buffer[Offset + 2u],
                    "WriteBigEndian16 trailing guard",
                    Location);
                ::Check(
                    Value == ::MoMileFixedIntegerReadBigEndian16(
                        Buffer + Offset),
                    "ReadBigEndian16 round-trip",
                    Location);

                for (MO_UINT8& Byte : Buffer)
                {
                    Byte = static_cast<MO_UINT8>(0x5Au);
                }

                ::MoMileFixedIntegerWriteLittleEndian16(
                    Buffer + Offset,
                    Value);
                ::Check(
                    static_cast<MO_UINT8>(0x5Au) == Buffer[Offset - 1u],
                    "WriteLittleEndian16 leading guard",
                    Location);
                ::Check(
                    LowByte == Buffer[Offset + 0u],
                    "WriteLittleEndian16 byte 0",
                    Location);
                ::Check(
                    HighByte == Buffer[Offset + 1u],
                    "WriteLittleEndian16 byte 1",
                    Location);
                ::Check(
                    static_cast<MO_UINT8>(0x5Au) == Buffer[Offset + 2u],
                    "WriteLittleEndian16 trailing guard",
                    Location);
                ::Check(
                    Value == ::MoMileFixedIntegerReadLittleEndian16(
                        Buffer + Offset),
                    "ReadLittleEndian16 round-trip",
                    Location);
            }
        };

        Verify(static_cast<MO_UINT16>(0x0000u), 0x00u, 0x00u);
        Verify(static_cast<MO_UINT16>(0x1234u), 0x12u, 0x34u);
        Verify(static_cast<MO_UINT16>(0x8001u), 0x80u, 0x01u);
        Verify(static_cast<MO_UINT16>(0xFFFFu), 0xFFu, 0xFFu);

        std::printf(
            "MoMileFixedIntegerReadWrite16Test passed.\n");
    }

    void MoMileFixedIntegerReadWrite32Test()
    {
        auto Verify = [](
            MO_UINT32 Value,
            MO_UINT8 Byte0,
            MO_UINT8 Byte1,
            MO_UINT8 Byte2,
            MO_UINT8 Byte3,
            std::source_location const& Location =
            std::source_location::current())
        {
            for (unsigned int Offset = 1u; Offset <= 5u; ++Offset)
            {
                MO_UINT8 Buffer[12] = {};
                for (MO_UINT8& Byte : Buffer)
                {
                    Byte = static_cast<MO_UINT8>(0xA5u);
                }

                ::MoMileFixedIntegerWriteBigEndian32(Buffer + Offset, Value);
                ::Check(
                    static_cast<MO_UINT8>(0xA5u) == Buffer[Offset - 1u],
                    "WriteBigEndian32 leading guard",
                    Location);
                ::Check(
                    Byte0 == Buffer[Offset + 0u],
                    "WriteBigEndian32 byte 0",
                    Location);
                ::Check(
                    Byte1 == Buffer[Offset + 1u],
                    "WriteBigEndian32 byte 1",
                    Location);
                ::Check(
                    Byte2 == Buffer[Offset + 2u],
                    "WriteBigEndian32 byte 2",
                    Location);
                ::Check(
                    Byte3 == Buffer[Offset + 3u],
                    "WriteBigEndian32 byte 3",
                    Location);
                ::Check(
                    static_cast<MO_UINT8>(0xA5u) == Buffer[Offset + 4u],
                    "WriteBigEndian32 trailing guard",
                    Location);
                ::Check(
                    Value == ::MoMileFixedIntegerReadBigEndian32(
                        Buffer + Offset),
                    "ReadBigEndian32 round-trip",
                    Location);

                for (MO_UINT8& Byte : Buffer)
                {
                    Byte = static_cast<MO_UINT8>(0x5Au);
                }

                ::MoMileFixedIntegerWriteLittleEndian32(
                    Buffer + Offset,
                    Value);
                ::Check(
                    static_cast<MO_UINT8>(0x5Au) == Buffer[Offset - 1u],
                    "WriteLittleEndian32 leading guard",
                    Location);
                ::Check(
                    Byte3 == Buffer[Offset + 0u],
                    "WriteLittleEndian32 byte 0",
                    Location);
                ::Check(
                    Byte2 == Buffer[Offset + 1u],
                    "WriteLittleEndian32 byte 1",
                    Location);
                ::Check(
                    Byte1 == Buffer[Offset + 2u],
                    "WriteLittleEndian32 byte 2",
                    Location);
                ::Check(
                    Byte0 == Buffer[Offset + 3u],
                    "WriteLittleEndian32 byte 3",
                    Location);
                ::Check(
                    static_cast<MO_UINT8>(0x5Au) == Buffer[Offset + 4u],
                    "WriteLittleEndian32 trailing guard",
                    Location);
                ::Check(
                    Value == ::MoMileFixedIntegerReadLittleEndian32(
                        Buffer + Offset),
                    "ReadLittleEndian32 round-trip",
                    Location);
            }
        };

        Verify(0x00000000u, 0x00u, 0x00u, 0x00u, 0x00u);
        Verify(0x12345678u, 0x12u, 0x34u, 0x56u, 0x78u);
        Verify(0x80000001u, 0x80u, 0x00u, 0x00u, 0x01u);
        Verify(0xFFFFFFFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu);

        std::printf(
            "MoMileFixedIntegerReadWrite32Test passed.\n");
    }

    void MoMileFixedIntegerReadWrite64Test()
    {
        auto Verify = [](
            MO_UINT64 Value,
            MO_UINT8 const (&BigEndianBytes)[8],
            std::source_location const& Location =
            std::source_location::current())
        {
            for (unsigned int Offset = 1u; Offset <= 9u; ++Offset)
            {
                MO_UINT8 Buffer[20] = {};
                for (MO_UINT8& Byte : Buffer)
                {
                    Byte = static_cast<MO_UINT8>(0xA5u);
                }

                ::MoMileFixedIntegerWriteBigEndian64(Buffer + Offset, Value);
                ::Check(
                    static_cast<MO_UINT8>(0xA5u) == Buffer[Offset - 1u],
                    "WriteBigEndian64 leading guard",
                    Location);
                for (unsigned int Index = 0; Index < 8u; ++Index)
                {
                    ::Check(
                        BigEndianBytes[Index] == Buffer[Offset + Index],
                        "WriteBigEndian64 byte mismatch",
                        Location);
                }
                ::Check(
                    static_cast<MO_UINT8>(0xA5u) == Buffer[Offset + 8u],
                    "WriteBigEndian64 trailing guard",
                    Location);
                ::Check(
                    Value == ::MoMileFixedIntegerReadBigEndian64(
                        Buffer + Offset),
                    "ReadBigEndian64 round-trip",
                    Location);

                for (MO_UINT8& Byte : Buffer)
                {
                    Byte = static_cast<MO_UINT8>(0x5Au);
                }

                ::MoMileFixedIntegerWriteLittleEndian64(
                    Buffer + Offset,
                    Value);
                ::Check(
                    static_cast<MO_UINT8>(0x5Au) == Buffer[Offset - 1u],
                    "WriteLittleEndian64 leading guard",
                    Location);
                for (unsigned int Index = 0; Index < 8u; ++Index)
                {
                    ::Check(
                        BigEndianBytes[7u - Index] == Buffer[Offset + Index],
                        "WriteLittleEndian64 byte mismatch",
                        Location);
                }
                ::Check(
                    static_cast<MO_UINT8>(0x5Au) == Buffer[Offset + 8u],
                    "WriteLittleEndian64 trailing guard",
                    Location);
                ::Check(
                    Value == ::MoMileFixedIntegerReadLittleEndian64(
                        Buffer + Offset),
                    "ReadLittleEndian64 round-trip",
                    Location);
            }
        };

        MO_UINT8 const ZeroBytes[8] =
        {
            0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u
        };
        MO_UINT8 const PatternBytes[8] =
        {
            0x01u, 0x23u, 0x45u, 0x67u, 0x89u, 0xABu, 0xCDu, 0xEFu
        };
        MO_UINT8 const EdgeBytes[8] =
        {
            0x80u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x01u
        };
        MO_UINT8 const MaxBytes[8] =
        {
            0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu
        };

        Verify(0x0000000000000000ull, ZeroBytes);
        Verify(0x0123456789ABCDEFull, PatternBytes);
        Verify(0x8000000000000001ull, EdgeBytes);
        Verify(0xFFFFFFFFFFFFFFFFull, MaxBytes);

        std::printf(
            "MoMileFixedIntegerReadWrite64Test passed.\n");
    }

    void MoMileFixedIntegerReadWriteTest()
    {
#if (MO_POINTER_SIZE == 8)
        MO_UINTN const Value =
            static_cast<MO_UINTN>(0x0123456789ABCDEFull);
        MO_UINT8 const ExpectedBigEndian[MO_POINTER_SIZE] =
        {
            0x01u, 0x23u, 0x45u, 0x67u, 0x89u, 0xABu, 0xCDu, 0xEFu
        };
#elif (MO_POINTER_SIZE == 4)
        MO_UINTN const Value =
            static_cast<MO_UINTN>(0x12345678u);
        MO_UINT8 const ExpectedBigEndian[MO_POINTER_SIZE] =
        {
            0x12u, 0x34u, 0x56u, 0x78u
        };
#elif (MO_POINTER_SIZE == 2)
        MO_UINTN const Value =
            static_cast<MO_UINTN>(0x1234u);
        MO_UINT8 const ExpectedBigEndian[MO_POINTER_SIZE] =
        {
            0x12u, 0x34u
        };
#elif (MO_POINTER_SIZE == 1)
        MO_UINTN const Value =
            static_cast<MO_UINTN>(0x5Au);
        MO_UINT8 const ExpectedBigEndian[MO_POINTER_SIZE] =
        {
            0x5Au
        };
#else
#error "[Mile.Mobility.Utilities.FixedInteger.Tests] Unsupported platform."
#endif

        for (unsigned int Offset = 1u; Offset <= 9u; ++Offset)
        {
            MO_UINT8 Buffer[20] = {};
            for (MO_UINT8& Byte : Buffer)
            {
                Byte = static_cast<MO_UINT8>(0xC3u);
            }

            ::MoMileFixedIntegerWriteBigEndian(Buffer + Offset, Value);
            ::Check(
                static_cast<MO_UINT8>(0xC3u) == Buffer[Offset - 1u],
                "WriteBigEndian native preserves leading guard");
            for (unsigned int Index = 0; Index < MO_POINTER_SIZE; ++Index)
            {
                ::Check(
                    ExpectedBigEndian[Index] == Buffer[Offset + Index],
                    "WriteBigEndian native byte mismatch");
            }
            ::Check(
                static_cast<MO_UINT8>(0xC3u) ==
                Buffer[Offset + MO_POINTER_SIZE],
                "WriteBigEndian native preserves trailing guard");
            ::Check(
                Value == ::MoMileFixedIntegerReadBigEndian(Buffer + Offset),
                "ReadBigEndian native reads written value");

            for (MO_UINT8& Byte : Buffer)
            {
                Byte = static_cast<MO_UINT8>(0x3Cu);
            }

            ::MoMileFixedIntegerWriteLittleEndian(Buffer + Offset, Value);
            ::Check(
                static_cast<MO_UINT8>(0x3Cu) == Buffer[Offset - 1u],
                "WriteLittleEndian native preserves leading guard");
            for (unsigned int Index = 0; Index < MO_POINTER_SIZE; ++Index)
            {
                ::Check(
                    ExpectedBigEndian[MO_POINTER_SIZE - 1u - Index] ==
                    Buffer[Offset + Index],
                    "WriteLittleEndian native byte mismatch");
            }
            ::Check(
                static_cast<MO_UINT8>(0x3Cu) ==
                Buffer[Offset + MO_POINTER_SIZE],
                "WriteLittleEndian native preserves trailing guard");
            ::Check(
                Value == ::MoMileFixedIntegerReadLittleEndian(Buffer + Offset),
                "ReadLittleEndian native reads written value");
        }

        std::printf(
            "MoMileFixedIntegerReadWriteTest passed.\n");
    }

    void MoMileFixedIntegerSequenceCompare8Test()
    {
        auto Test = [](
            MO_UINT8 Left,
            MO_UINT8 Right,
            MO_INT8 Expected,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_INT8 Actual = ::MoMileFixedIntegerSequenceCompare8(
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            MO_INT8 Reverse = ::MoMileFixedIntegerSequenceCompare8(
                Right,
                Left);

            MO_UINT8 const Difference =
                static_cast<MO_UINT8>(Left - Right);

            if (Difference == static_cast<MO_UINT8>(0x80u))
            {
                ::Check(
                    static_cast<MO_INT8>(-128) == Reverse,
                    Message,
                    Location);
            }
            else
            {
                ::Check(
                    Actual == static_cast<MO_INT8>(-Reverse),
                    Message,
                    Location);
            }
        };

        Test(0, 0, 0, "sequence compare 8 accepts equal zero");
        Test(0, 255, 1, "sequence compare 8 handles forward wrap");
        Test(255, 0, -1, "sequence compare 8 handles backward wrap");
        Test(127, 0, 127, "sequence compare 8 accepts max positive");
        Test(0, 127, -127, "sequence compare 8 accepts max negative");
        Test(
            128,
            0,
            static_cast<MO_INT8>(-128),
            "sequence compare 8 returns half-range distance");
        Test(
            129,
            0,
            static_cast<MO_INT8>(-127),
            "sequence compare 8 maps half-range plus one to -127");

        for (unsigned int Left = 0; Left < 256u; ++Left)
        {
            for (unsigned int Right = 0; Right < 256u; ++Right)
            {
                MO_UINT8 const LeftValue = static_cast<MO_UINT8>(Left);
                MO_UINT8 const RightValue = static_cast<MO_UINT8>(Right);
                Test(
                    LeftValue,
                    RightValue,
                    ReferenceSequenceCompare(LeftValue, RightValue),
                    "sequence compare 8 exhaustive mismatch");
            }
        }

        std::printf(
            "MoMileFixedIntegerSequenceCompare8Test passed.\n");
    }

    void MoMileFixedIntegerSequenceCompare16Test()
    {
        auto Test = [](
            MO_UINT16 Left,
            MO_UINT16 Right,
            MO_INT16 Expected,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_INT16 Actual = ::MoMileFixedIntegerSequenceCompare16(
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            MO_INT16 Reverse = ::MoMileFixedIntegerSequenceCompare16(
                Right,
                Left);

            MO_UINT16 const Difference =
                static_cast<MO_UINT16>(Left - Right);

            if (Difference == static_cast<MO_UINT16>(0x8000u))
            {
                ::Check(
                    static_cast<MO_INT16>(-32768) == Reverse,
                    Message,
                    Location);
            }
            else
            {
                ::Check(
                    Actual == static_cast<MO_INT16>(-Reverse),
                    Message,
                    Location);
            }
        };

        Test(0, 0, 0, "sequence compare 16 accepts equal zero");
        Test(0, 65535, 1, "sequence compare 16 handles forward wrap");
        Test(65535, 0, -1, "sequence compare 16 handles backward wrap");
        Test(32767, 0, 32767, "sequence compare 16 accepts max positive");
        Test(0, 32767, -32767, "sequence compare 16 accepts max negative");
        Test(
            32768,
            0,
            static_cast<MO_INT16>(-32768),
            "sequence compare 16 returns half-range distance");
        Test(
            32769,
            0,
            static_cast<MO_INT16>(-32767),
            "sequence compare 16 maps half-range plus one to -32767");

        for (MO_UINT16 Left : FixedIntegerSamples<MO_UINT16>::Values)
        {
            for (MO_UINT16 Right : FixedIntegerSamples<MO_UINT16>::Values)
            {
                Test(
                    Left,
                    Right,
                    ReferenceSequenceCompare(Left, Right),
                    "sequence compare 16 sampled mismatch");
            }
        }

        std::printf(
            "MoMileFixedIntegerSequenceCompare16Test passed.\n");
    }

    void MoMileFixedIntegerSequenceCompare32Test()
    {
        auto Test = [](
            MO_UINT32 Left,
            MO_UINT32 Right,
            MO_INT32 Expected,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_INT32 Actual = ::MoMileFixedIntegerSequenceCompare32(
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            MO_INT32 Reverse = ::MoMileFixedIntegerSequenceCompare32(
                Right,
                Left);

            MO_UINT32 const Difference =
                static_cast<MO_UINT32>(Left - Right);

            if (Difference == static_cast<MO_UINT32>(0x80000000u))
            {
                ::Check(
                    static_cast<MO_INT32>(
                        static_cast<MO_UINT32>(0x80000000u)) == Reverse,
                    Message,
                    Location);
            }
            else
            {
                ::Check(Actual == -Reverse, Message, Location);
            }
        };

        Test(0, 0, 0, "sequence compare 32 accepts equal zero");
        Test(0, 0xFFFFFFFFu, 1, "sequence compare 32 handles forward wrap");
        Test(0xFFFFFFFFu, 0, -1, "sequence compare 32 handles backward wrap");
        Test(
            0x7FFFFFFFu,
            0,
            0x7FFFFFFF,
            "sequence compare 32 accepts max positive");
        Test(
            0,
            0x7FFFFFFFu,
            -2147483647,
            "sequence compare 32 accepts max negative");
        Test(
            0x80000000u,
            0,
            static_cast<MO_INT32>(static_cast<MO_UINT32>(0x80000000u)),
            "sequence compare 32 returns half-range distance");
        Test(
            0x80000001u,
            0,
            -2147483647,
            "sequence compare 32 maps half-range plus one to -2147483647");

        for (MO_UINT32 Left : FixedIntegerSamples<MO_UINT32>::Values)
        {
            for (MO_UINT32 Right : FixedIntegerSamples<MO_UINT32>::Values)
            {
                Test(
                    Left,
                    Right,
                    ReferenceSequenceCompare(Left, Right),
                    "sequence compare 32 sampled mismatch");
            }
        }

        std::printf(
            "MoMileFixedIntegerSequenceCompare32Test passed.\n");
    }

    void MoMileFixedIntegerSequenceCompare64Test()
    {
        auto Test = [](
            MO_UINT64 Left,
            MO_UINT64 Right,
            MO_INT64 Expected,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_INT64 Actual = ::MoMileFixedIntegerSequenceCompare64(
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            MO_INT64 Reverse = ::MoMileFixedIntegerSequenceCompare64(
                Right,
                Left);

            MO_UINT64 const Difference =
                static_cast<MO_UINT64>(Left - Right);

            if (Difference == 0x8000000000000000ull)
            {
                ::Check(
                    static_cast<MO_INT64>(
                        static_cast<MO_UINT64>(0x8000000000000000ull)) ==
                    Reverse,
                    Message,
                    Location);
            }
            else
            {
                ::Check(Actual == -Reverse, Message, Location);
            }
        };

        Test(0, 0, 0, "sequence compare 64 accepts equal zero");
        Test(
            0,
            0xFFFFFFFFFFFFFFFFull,
            1,
            "sequence compare 64 handles forward wrap");
        Test(
            0xFFFFFFFFFFFFFFFFull,
            0,
            -1,
            "sequence compare 64 handles backward wrap");
        Test(
            0x7FFFFFFFFFFFFFFFull,
            0,
            0x7FFFFFFFFFFFFFFFll,
            "sequence compare 64 accepts max positive");
        Test(
            0,
            0x7FFFFFFFFFFFFFFFull,
            -0x7FFFFFFFFFFFFFFFll,
            "sequence compare 64 accepts max negative");
        Test(
            0x8000000000000000ull,
            0,
            static_cast<MO_INT64>(
                static_cast<MO_UINT64>(0x8000000000000000ull)),
            "sequence compare 64 returns half-range distance");
        Test(
            0x8000000000000001ull,
            0,
            -9223372036854775807ll,
            "sequence compare 64 maps half-range plus one to negative");

        for (MO_UINT64 Left : FixedIntegerSamples<MO_UINT64>::Values)
        {
            for (MO_UINT64 Right : FixedIntegerSamples<MO_UINT64>::Values)
            {
                Test(
                    Left,
                    Right,
                    ReferenceSequenceCompare(Left, Right),
                    "sequence compare 64 sampled mismatch");
            }
        }

        std::printf(
            "MoMileFixedIntegerSequenceCompare64Test passed.\n");
    }

    void MoMileFixedIntegerSequenceCompareTest()
    {
        auto Test = [](
            MO_UINTN Left,
            MO_UINTN Right,
            MO_INTN Expected,
            std::string_view Message = {},
            std::source_location const& Location =
            std::source_location::current())
        {
            MO_INTN Actual = ::MoMileFixedIntegerSequenceCompare(
                Left,
                Right);

            ::Check(Expected == Actual, Message, Location);

            MO_INTN Reverse = ::MoMileFixedIntegerSequenceCompare(
                Right,
                Left);

            MO_UINTN const Difference =
                static_cast<MO_UINTN>(Left - Right);

            if (Difference == SignBitOf<MO_UINTN>())
            {
                ::Check(Expected == Reverse, Message, Location);
            }
            else
            {
                ::Check(
                    Actual == static_cast<MO_INTN>(-Reverse),
                    Message,
                    Location);
            }
        };

        if constexpr (sizeof(MO_UINTN) == 1)
        {
            for (unsigned int Left = 0; Left < 256u; ++Left)
            {
                for (unsigned int Right = 0; Right < 256u; ++Right)
                {
                    MO_UINTN const LeftValue = static_cast<MO_UINTN>(Left);
                    MO_UINTN const RightValue = static_cast<MO_UINTN>(Right);
                    Test(
                        LeftValue,
                        RightValue,
                        ReferenceSequenceCompare(LeftValue, RightValue),
                        "native sequence compare mismatch");
                }
            }
        }
        else
        {
            for (MO_UINTN Left : FixedIntegerSamples<MO_UINTN>::Values)
            {
                for (MO_UINTN Right : FixedIntegerSamples<MO_UINTN>::Values)
                {
                    Test(
                        Left,
                        Right,
                        ReferenceSequenceCompare(Left, Right),
                        "native sequence compare mismatch");
                }
            }
        }

        std::printf(
            "MoMileFixedIntegerSequenceCompareTest passed.\n");
    }
}

MO_EXTERN_C MO_VOID MoMileFixedIntegerTests()
{
    std::printf("Mile.Mobility.Utilities.FixedInteger Tests\n\n");

    ::MoMileFixedIntegerCheckedAddition8Test();
    ::MoMileFixedIntegerCheckedSubtraction8Test();
    ::MoMileFixedIntegerCheckedMultiplication8Test();

    ::MoMileFixedIntegerCheckedAddition16Test();
    ::MoMileFixedIntegerCheckedSubtraction16Test();
    ::MoMileFixedIntegerCheckedMultiplication16Test();

    ::MoMileFixedIntegerCheckedAddition32Test();
    ::MoMileFixedIntegerCheckedSubtraction32Test();
    ::MoMileFixedIntegerCheckedMultiplication32Test();

    ::MoMileFixedIntegerCheckedAddition64Test();
    ::MoMileFixedIntegerCheckedSubtraction64Test();
    ::MoMileFixedIntegerCheckedMultiplication64Test();

    ::MoMileFixedIntegerCheckedAdditionTest();
    ::MoMileFixedIntegerCheckedSubtractionTest();
    ::MoMileFixedIntegerCheckedMultiplicationTest();

    ::MoMileFixedIntegerReadWrite8Test();
    ::MoMileFixedIntegerReadWrite16Test();
    ::MoMileFixedIntegerReadWrite32Test();
    ::MoMileFixedIntegerReadWrite64Test();
    ::MoMileFixedIntegerReadWriteTest();

    ::MoMileFixedIntegerSequenceCompare8Test();
    ::MoMileFixedIntegerSequenceCompare16Test();
    ::MoMileFixedIntegerSequenceCompare32Test();
    ::MoMileFixedIntegerSequenceCompare64Test();
    ::MoMileFixedIntegerSequenceCompareTest();

    std::printf("\nAll MoMileFixedInteger tests passed.\n");
}
