/*
 * PROJECT:    Mouri Internal Library Essentials
 * FILE:       Mile.Mobility.Utilities.MemoryAccess.Tests.cpp
 * PURPOSE:    Implementation for Mile.Mobility.Utilities.MemoryAccess Tests
 *
 * LICENSE:    The MIT License
 *
 * MAINTAINER: MouriNaruto (Kenji.Mouri@outlook.com)
 */

#include <Windows.h>

#include <Mile.Mobility.Utilities.MemoryAccess.h>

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
    template <typename ValueType>
    struct GuardedAtomicSlot
    {
        alignas(ValueType) MO_UINT8 LeadingGuard[sizeof(ValueType)];
        ValueType volatile Value;
        MO_UINT8 TrailingGuard[sizeof(ValueType)];
    };

    constexpr MO_UINT8 GuardByteOf(
        MO_UINTN Index,
        MO_UINT8 Salt)
    {
        return static_cast<MO_UINT8>(
            (0xA5u ^ Salt) + static_cast<MO_UINT8>(Index * 29u));
    }

    template <typename ValueType>
    void InitializeGuardedSlot(
        GuardedAtomicSlot<ValueType>& Slot,
        ValueType InitialValue,
        MO_UINT8 Salt)
    {
        for (MO_UINTN Index = 0; Index < sizeof(ValueType); ++Index)
        {
            Slot.LeadingGuard[Index] = GuardByteOf(Index, Salt);
            Slot.TrailingGuard[Index] = GuardByteOf(
                Index,
                static_cast<MO_UINT8>(Salt ^ 0x5Au));
        }

        Slot.Value = InitialValue;
    }

    template <typename ValueType>
    void VerifyGuardedSlot(
        GuardedAtomicSlot<ValueType> const& Slot,
        MO_UINT8 Salt,
        std::string_view Message,
        std::source_location const& Location =
        std::source_location::current())
    {
        for (MO_UINTN Index = 0; Index < sizeof(ValueType); ++Index)
        {
            MO_UINT8 ExpectedLeading = GuardByteOf(Index, Salt);
            MO_UINT8 ExpectedTrailing = GuardByteOf(
                Index,
                static_cast<MO_UINT8>(Salt ^ 0x5Au));
            if (Slot.LeadingGuard[Index] != ExpectedLeading ||
                Slot.TrailingGuard[Index] != ExpectedTrailing)
            {
                Fail(Message, Location);
            }
        }
    }

    template <typename ValueType>
    struct MemoryAccessSamples;

    template <>
    struct MemoryAccessSamples<MO_UINT8>
    {
        static constexpr MO_UINT8 Values[] =
        {
            0x00u,
            0x01u,
            0x02u,
            0x55u,
            0x7Eu,
            0x7Fu,
            0x80u,
            0x81u,
            0xAAu,
            0xFEu,
            0xFFu,
        };
    };

    template <>
    struct MemoryAccessSamples<MO_UINT16>
    {
        static constexpr MO_UINT16 Values[] =
        {
            0x0000u,
            0x0001u,
            0x007Fu,
            0x0080u,
            0x00FFu,
            0x0100u,
            0x1234u,
            0x5555u,
            0x7FFEu,
            0x7FFFu,
            0x8000u,
            0x8001u,
            0xAAAAu,
            0xFEDCba98u & 0xFFFFu,
            0xFFFEu,
            0xFFFFu,
        };
    };

    template <>
    struct MemoryAccessSamples<MO_UINT32>
    {
        static constexpr MO_UINT32 Values[] =
        {
            0x00000000u,
            0x00000001u,
            0x0000007Fu,
            0x00000080u,
            0x000000FFu,
            0x00007FFFu,
            0x00008000u,
            0x0000FFFFu,
            0x00010000u,
            0x12345678u,
            0x55555555u,
            0x7FFFFFFEu,
            0x7FFFFFFFu,
            0x80000000u,
            0x80000001u,
            0xAAAAAAAAu,
            0x89ABCDEFu,
            0xFFFFFFFEu,
            0xFFFFFFFFu,
        };
    };

    template <>
    struct MemoryAccessSamples<MO_UINT64>
    {
        static constexpr MO_UINT64 Values[] =
        {
            0x0000000000000000ull,
            0x0000000000000001ull,
            0x000000000000007Full,
            0x0000000000000080ull,
            0x00000000000000FFull,
            0x000000007FFFFFFFull,
            0x0000000080000000ull,
            0x00000000FFFFFFFFull,
            0x0000000100000000ull,
            0x0123456789ABCDEFull,
            0x5555555555555555ull,
            0x7FFFFFFFFFFFFFFEull,
            0x7FFFFFFFFFFFFFFFull,
            0x8000000000000000ull,
            0x8000000000000001ull,
            0xAAAAAAAAAAAAAAAAull,
            0xFEDCBA9876543210ull,
            0xFFFFFFFFFFFFFFFEull,
            0xFFFFFFFFFFFFFFFFull,
        };
    };

    template <typename ValueType, typename OperationType>
    void RunCompareExchangeIntegerSuite(
        OperationType Operation,
        std::string_view GuardFailureMessage,
        std::string_view MismatchMessage)
    {
        MO_UINT8 Salt = 0x11u;

        for (ValueType Initial : MemoryAccessSamples<ValueType>::Values)
        {
            for (ValueType Comparand : MemoryAccessSamples<ValueType>::Values)
            {
                for (ValueType Exchange :
                MemoryAccessSamples<ValueType>::Values)
                {
                    GuardedAtomicSlot<ValueType> Slot = {};
                    InitializeGuardedSlot(Slot, Initial, Salt);

                    ValueType Previous = Operation(
                        &Slot.Value,
                        Exchange,
                        Comparand);
                    ValueType ExpectedFinal =
                        (Initial == Comparand) ? Exchange : Initial;

                    Check(
                        Previous == Initial && Slot.Value == ExpectedFinal,
                        MismatchMessage);
                    VerifyGuardedSlot(Slot, Salt, GuardFailureMessage);

                    Salt = static_cast<MO_UINT8>(Salt + 3u);
                }
            }
        }
    }
}

namespace
{
    void MoMileInterlockedCompareExchange8Test()
    {
        RunCompareExchangeIntegerSuite<MO_UINT8>(
            ::MoMileInterlockedCompareExchange8,
            "CompareExchange8 corrupted guard bytes",
            "CompareExchange8 result or destination mismatch");

        std::printf("MoMileInterlockedCompareExchange8Test passed.\n");
    }

    void MoMileInterlockedCompareExchange16Test()
    {
        RunCompareExchangeIntegerSuite<MO_UINT16>(
            ::MoMileInterlockedCompareExchange16,
            "CompareExchange16 corrupted guard bytes",
            "CompareExchange16 result or destination mismatch");

        std::printf("MoMileInterlockedCompareExchange16Test passed.\n");
    }

    void MoMileInterlockedCompareExchange32Test()
    {
        RunCompareExchangeIntegerSuite<MO_UINT32>(
            ::MoMileInterlockedCompareExchange32,
            "CompareExchange32 corrupted guard bytes",
            "CompareExchange32 result or destination mismatch");

        std::printf("MoMileInterlockedCompareExchange32Test passed.\n");
    }

    void MoMileInterlockedCompareExchange64Test()
    {
        RunCompareExchangeIntegerSuite<MO_UINT64>(
            ::MoMileInterlockedCompareExchange64,
            "CompareExchange64 corrupted guard bytes",
            "CompareExchange64 result or destination mismatch");

        std::printf("MoMileInterlockedCompareExchange64Test passed.\n");
    }

    void MoMileInterlockedCompareExchangePointerTest()
    {
        MO_UINT64 AnchorBuffer[4] = {};
        MO_POINTER const PointerSamples[] =
        {
            MO_NULL,
            &AnchorBuffer[0],
            &AnchorBuffer[1],
            &AnchorBuffer[2],
            &AnchorBuffer[3],
            reinterpret_cast<MO_POINTER>(static_cast<MO_UINTN>(1u)),
            reinterpret_cast<MO_POINTER>(MO_INTN_MAX),
            reinterpret_cast<MO_POINTER>(
                static_cast<MO_UINTN>(MO_INTN_MAX) + static_cast<MO_UINTN>(1u)),
            reinterpret_cast<MO_POINTER>(MO_UINTN_MAX),
        };

        MO_UINT8 Salt = 0x23u;
        for (MO_POINTER Initial : PointerSamples)
        {
            for (MO_POINTER Comparand : PointerSamples)
            {
                for (MO_POINTER Exchange : PointerSamples)
                {
                    GuardedAtomicSlot<MO_POINTER> Slot = {};
                    InitializeGuardedSlot(Slot, Initial, Salt);

                    MO_POINTER Previous =
                        ::MoMileInterlockedCompareExchangePointer(
                            &Slot.Value,
                            Exchange,
                            Comparand);
                    MO_POINTER ExpectedFinal =
                        (Initial == Comparand) ? Exchange : Initial;

                    Check(
                        Previous == Initial && Slot.Value == ExpectedFinal,
                        "CompareExchangePointer result or target mismatch");
                    VerifyGuardedSlot(
                        Slot,
                        Salt,
                        "CompareExchangePointer corrupted guard bytes");

                    Salt = static_cast<MO_UINT8>(Salt + 5u);
                }
            }
        }

        std::printf("MoMileInterlockedCompareExchangePointerTest passed.\n");
    }

    void MoMileInterlockedExchange32Test()
    {
        MO_UINT8 Salt = 0x37u;

        for (MO_UINT32 Initial : MemoryAccessSamples<MO_UINT32>::Values)
        {
            for (MO_UINT32 Next : MemoryAccessSamples<MO_UINT32>::Values)
            {
                GuardedAtomicSlot<MO_UINT32> Slot = {};
                InitializeGuardedSlot(Slot, Initial, Salt);

                MO_UINT32 Previous = ::MoMileInterlockedExchange32(
                    &Slot.Value,
                    Next);

                Check(
                    Previous == Initial && Slot.Value == Next,
                    "Exchange32 result or target mismatch");
                VerifyGuardedSlot(
                    Slot,
                    Salt,
                    "Exchange32 corrupted guard bytes");

                Salt = static_cast<MO_UINT8>(Salt + 7u);
            }
        }

        std::printf("MoMileInterlockedExchange32Test passed.\n");
    }

    void MoMileInterlockedExchangePointerTest()
    {
        MO_UINT64 AnchorBuffer[4] = {};
        MO_POINTER const PointerSamples[] =
        {
            MO_NULL,
            &AnchorBuffer[0],
            &AnchorBuffer[1],
            &AnchorBuffer[2],
            &AnchorBuffer[3],
            reinterpret_cast<MO_POINTER>(static_cast<MO_UINTN>(1u)),
            reinterpret_cast<MO_POINTER>(MO_INTN_MAX),
            reinterpret_cast<MO_POINTER>(
                static_cast<MO_UINTN>(MO_INTN_MAX) + static_cast<MO_UINTN>(1u)),
            reinterpret_cast<MO_POINTER>(MO_UINTN_MAX),
        };

        MO_UINT8 Salt = 0x4Bu;
        for (MO_POINTER Initial : PointerSamples)
        {
            for (MO_POINTER Next : PointerSamples)
            {
                GuardedAtomicSlot<MO_POINTER> Slot = {};
                InitializeGuardedSlot(Slot, Initial, Salt);

                MO_POINTER Previous = ::MoMileInterlockedExchangePointer(
                    &Slot.Value,
                    Next);

                Check(
                    Previous == Initial && Slot.Value == Next,
                    "ExchangePointer result or target mismatch");
                VerifyGuardedSlot(
                    Slot,
                    Salt,
                    "ExchangePointer corrupted guard bytes");

                Salt = static_cast<MO_UINT8>(Salt + 9u);
            }
        }

        std::printf("MoMileInterlockedExchangePointerTest passed.\n");
    }

    void MoMileInterlockedIncrement32Test()
    {
        MO_UINT8 Salt = 0x5Du;

        for (MO_UINT32 Initial : MemoryAccessSamples<MO_UINT32>::Values)
        {
            GuardedAtomicSlot<MO_UINT32> Slot = {};
            InitializeGuardedSlot(Slot, Initial, Salt);

            MO_UINT32 Expected = static_cast<MO_UINT32>(Initial + 1u);
            MO_UINT32 Result = ::MoMileInterlockedIncrement32(&Slot.Value);

            Check(
                Result == Expected && Slot.Value == Expected,
                "Increment32 result or addend mismatch");
            VerifyGuardedSlot(
                Slot,
                Salt,
                "Increment32 corrupted guard bytes");

            Salt = static_cast<MO_UINT8>(Salt + 11u);
        }

        GuardedAtomicSlot<MO_UINT32> SequenceSlot = {};
        InitializeGuardedSlot(SequenceSlot, 0xFFFFFFFEu, Salt);
        Check(
            ::MoMileInterlockedIncrement32(&SequenceSlot.Value) == 0xFFFFFFFFu,
            "Increment32 pre-wrap step mismatch");
        Check(
            ::MoMileInterlockedIncrement32(&SequenceSlot.Value) == 0x00000000u,
            "Increment32 wraparound to zero mismatch");
        Check(
            ::MoMileInterlockedIncrement32(&SequenceSlot.Value) == 0x00000001u,
            "Increment32 post-wrap step mismatch");
        VerifyGuardedSlot(
            SequenceSlot,
            Salt,
            "Increment32 sequence corrupted guard bytes");

        std::printf("MoMileInterlockedIncrement32Test passed.\n");
    }

    void MoMileInterlockedDecrement32Test()
    {
        MO_UINT8 Salt = 0x6Fu;

        for (MO_UINT32 Initial : MemoryAccessSamples<MO_UINT32>::Values)
        {
            GuardedAtomicSlot<MO_UINT32> Slot = {};
            InitializeGuardedSlot(Slot, Initial, Salt);

            MO_UINT32 Expected = static_cast<MO_UINT32>(Initial - 1u);
            MO_UINT32 Result = ::MoMileInterlockedDecrement32(&Slot.Value);

            Check(
                Result == Expected && Slot.Value == Expected,
                "Decrement32 result or addend mismatch");
            VerifyGuardedSlot(
                Slot,
                Salt,
                "Decrement32 corrupted guard bytes");

            Salt = static_cast<MO_UINT8>(Salt + 13u);
        }

        GuardedAtomicSlot<MO_UINT32> SequenceSlot = {};
        InitializeGuardedSlot(SequenceSlot, 0x00000001u, Salt);
        Check(
            ::MoMileInterlockedDecrement32(&SequenceSlot.Value) == 0x00000000u,
            "Decrement32 step to zero mismatch");
        Check(
            ::MoMileInterlockedDecrement32(&SequenceSlot.Value) == 0xFFFFFFFFu,
            "Decrement32 wraparound to max mismatch");
        Check(
            ::MoMileInterlockedDecrement32(&SequenceSlot.Value) == 0xFFFFFFFEu,
            "Decrement32 post-wrap step mismatch");
        VerifyGuardedSlot(
            SequenceSlot,
            Salt,
            "Decrement32 sequence corrupted guard bytes");

        std::printf("MoMileInterlockedDecrement32Test passed.\n");
    }

    void MoMileInterlockedAnd32Test()
    {
        MO_UINT8 Salt = 0x71u;

        for (MO_UINT32 Initial : MemoryAccessSamples<MO_UINT32>::Values)
        {
            for (MO_UINT32 Mask : MemoryAccessSamples<MO_UINT32>::Values)
            {
                GuardedAtomicSlot<MO_UINT32> Slot = {};
                InitializeGuardedSlot(Slot, Initial, Salt);

                MO_UINT32 Expected = static_cast<MO_UINT32>(Initial & Mask);
                MO_UINT32 Previous = ::MoMileInterlockedAnd32(
                    &Slot.Value,
                    Mask);

                Check(
                    Previous == Initial && Slot.Value == Expected,
                    "And32 result or value mismatch");
                VerifyGuardedSlot(
                    Slot,
                    Salt,
                    "And32 corrupted guard bytes");

                Salt = static_cast<MO_UINT8>(Salt + 17u);
            }
        }

        std::printf("MoMileInterlockedAnd32Test passed.\n");
    }

    void MoMileInterlockedOr32Test()
    {
        MO_UINT8 Salt = 0x83u;

        for (MO_UINT32 Initial : MemoryAccessSamples<MO_UINT32>::Values)
        {
            for (MO_UINT32 Mask : MemoryAccessSamples<MO_UINT32>::Values)
            {
                GuardedAtomicSlot<MO_UINT32> Slot = {};
                InitializeGuardedSlot(Slot, Initial, Salt);

                MO_UINT32 Expected = static_cast<MO_UINT32>(Initial | Mask);
                MO_UINT32 Previous = ::MoMileInterlockedOr32(
                    &Slot.Value,
                    Mask);

                Check(
                    Previous == Initial && Slot.Value == Expected,
                    "Or32 result or value mismatch");
                VerifyGuardedSlot(
                    Slot,
                    Salt,
                    "Or32 corrupted guard bytes");

                Salt = static_cast<MO_UINT8>(Salt + 19u);
            }
        }

        std::printf("MoMileInterlockedOr32Test passed.\n");
    }

    void MoMileInterlockedXor32Test()
    {
        MO_UINT8 Salt = 0x95u;

        for (MO_UINT32 Initial : MemoryAccessSamples<MO_UINT32>::Values)
        {
            for (MO_UINT32 Mask : MemoryAccessSamples<MO_UINT32>::Values)
            {
                GuardedAtomicSlot<MO_UINT32> Slot = {};
                InitializeGuardedSlot(Slot, Initial, Salt);

                MO_UINT32 Expected = static_cast<MO_UINT32>(Initial ^ Mask);
                MO_UINT32 Previous = ::MoMileInterlockedXor32(
                    &Slot.Value,
                    Mask);

                Check(
                    Previous == Initial && Slot.Value == Expected,
                    "Xor32 result or value mismatch");
                VerifyGuardedSlot(
                    Slot,
                    Salt,
                    "Xor32 corrupted guard bytes");

                Salt = static_cast<MO_UINT8>(Salt + 23u);
            }
        }

        std::printf("MoMileInterlockedXor32Test passed.\n");
    }

    void MoMileMemoryBarriersTest()
    {
        GuardedAtomicSlot<MO_UINT32> LeftSlot = {};
        GuardedAtomicSlot<MO_UINT64> RightSlot = {};
        InitializeGuardedSlot(LeftSlot, 0x13572468u, 0xA7u);
        InitializeGuardedSlot(RightSlot, 0x0123456789ABCDEFull, 0xB9u);

        ::MoMileCompilerBarrier();
        LeftSlot.Value = 0x24681357u;
        ::MoMileCompilerBarrier();
        ::MoMileMemoryBarrier();
        RightSlot.Value = 0xFEDCBA9876543210ull;
        ::MoMileMemoryBarrier();
        ::MoMileCompilerBarrier();

        Check(
            LeftSlot.Value == 0x24681357u &&
            RightSlot.Value == 0xFEDCBA9876543210ull,
            "Barrier sequence clobbered surrounding state");
        VerifyGuardedSlot(
            LeftSlot,
            0xA7u,
            "Barrier sequence corrupted LeftSlot guard bytes");
        VerifyGuardedSlot(
            RightSlot,
            0xB9u,
            "Barrier sequence corrupted RightSlot guard bytes");

        std::printf("MoMileMemoryBarriersTest passed.\n");
    }
}

MO_EXTERN_C MO_VOID MoMileMemoryAccessTests()
{
    std::printf("Mile.Mobility.Utilities.MemoryAccess Tests\n\n");

    ::MoMileInterlockedCompareExchange8Test();
    ::MoMileInterlockedCompareExchange16Test();
    ::MoMileInterlockedCompareExchange32Test();
    ::MoMileInterlockedCompareExchange64Test();
    ::MoMileInterlockedCompareExchangePointerTest();

    ::MoMileInterlockedExchange32Test();
    ::MoMileInterlockedExchangePointerTest();

    ::MoMileInterlockedIncrement32Test();
    ::MoMileInterlockedDecrement32Test();

    ::MoMileInterlockedAnd32Test();
    ::MoMileInterlockedOr32Test();
    ::MoMileInterlockedXor32Test();

    ::MoMileMemoryBarriersTest();

    std::printf("\nAll MoMileMemoryAccess tests passed.\n");
}
