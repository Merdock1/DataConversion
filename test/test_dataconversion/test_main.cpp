#include <string.h>

#include <unity.h>

#if defined(ARDUINO)
#include <Arduino.h>
#endif

#include <DataConversion.h>

void setUp(void) {}
void tearDown(void) {}

// Compara dos valores por su patron de bits: es exacto, no depende del
// redondeo del framework de test y funciona igual con NaN o -0.0.
template <typename T>
static bool sameBits(T a, T b)
{
    return memcmp(&a, &b, sizeof(T)) == 0;
}

// ---------------------------------------------------------------------------
// int8 / uint8
// ---------------------------------------------------------------------------

static void test_merge_split_int8(void)
{
    TEST_ASSERT_EQUAL_HEX16(0xFBFB, DataConversion::mergeInt8ToUint16(-5, -5));
    TEST_ASSERT_EQUAL_HEX16(0x00FF, DataConversion::mergeInt8ToUint16(0, -1));
    TEST_ASSERT_EQUAL_HEX16(0x7F80, DataConversion::mergeInt8ToUint16(127, -128));

    int8_t high = 0;
    int8_t low = 0;
    DataConversion::splitUint16ToInt8(0xFBFB, high, low);
    TEST_ASSERT_EQUAL_INT8(-5, high);
    TEST_ASSERT_EQUAL_INT8(-5, low);

    DataConversion::splitUint16ToInt8(0x7F80, high, low);
    TEST_ASSERT_EQUAL_INT8(127, high);
    TEST_ASSERT_EQUAL_INT8(-128, low);
}

static void test_merge_split_uint8(void)
{
    TEST_ASSERT_EQUAL_HEX16(0xABCD, DataConversion::mergeUint8ToUint16(0xAB, 0xCD));
    TEST_ASSERT_EQUAL_HEX16(0xFF00, DataConversion::mergeUint8ToUint16(0xFF, 0x00));

    uint8_t high = 0;
    uint8_t low = 0;
    DataConversion::splitUint16ToUint8(0xABCD, high, low);
    TEST_ASSERT_EQUAL_UINT8(0xAB, high);
    TEST_ASSERT_EQUAL_UINT8(0xCD, low);
}

// ---------------------------------------------------------------------------
// int32 / uint32
// ---------------------------------------------------------------------------

static void test_merge_split_int32(void)
{
    TEST_ASSERT_EQUAL_INT32(0, DataConversion::mergeUint16ToInt32(0x0000, 0x0000));
    TEST_ASSERT_EQUAL_INT32(-1, DataConversion::mergeUint16ToInt32(0xFFFF, 0xFFFF));
    TEST_ASSERT_EQUAL_INT32(123456789, DataConversion::mergeUint16ToInt32(0x075B, 0xCD15));

    // 0x80000000 es el valor que disparaba comportamiento indefinido en la
    // version anterior: (int32_t)0x8000 << 16 no es representable.
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, DataConversion::mergeUint16ToInt32(0x8000, 0x0000));
    TEST_ASSERT_EQUAL_INT32(-2147483647, DataConversion::mergeUint16ToInt32(0x8000, 0x0001));
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, DataConversion::mergeUint16ToInt32(0x7FFF, 0xFFFF));
}

static void test_split_int32(void)
{
    uint16_t high = 0;
    uint16_t low = 0;

    DataConversion::splitInt32ToUint16(-1, high, low);
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, high);
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, low);

    DataConversion::splitInt32ToUint16(INT32_MIN, high, low);
    TEST_ASSERT_EQUAL_HEX16(0x8000, high);
    TEST_ASSERT_EQUAL_HEX16(0x0000, low);

    DataConversion::splitInt32ToUint16(-2147483647, high, low);
    TEST_ASSERT_EQUAL_HEX16(0x8000, high);
    TEST_ASSERT_EQUAL_HEX16(0x0001, low);

    DataConversion::splitInt32ToUint16(123456789, high, low);
    TEST_ASSERT_EQUAL_HEX16(0x075B, high);
    TEST_ASSERT_EQUAL_HEX16(0xCD15, low);
}

static void test_int32_round_trip(void)
{
    const int32_t values[] = {0, 1, -1, 123456789, -123456789, INT32_MAX, INT32_MIN, -2147483647};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        uint16_t high = 0;
        uint16_t low = 0;
        DataConversion::splitInt32ToUint16(values[i], high, low);
        TEST_ASSERT_EQUAL_INT32(values[i], DataConversion::mergeUint16ToInt32(high, low));
    }
}

static void test_merge_split_uint32(void)
{
    TEST_ASSERT_EQUAL_HEX32(0xDEADBEEF, DataConversion::mergeUint16ToUint32(0xDEAD, 0xBEEF));
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFF, DataConversion::mergeUint16ToUint32(0xFFFF, 0xFFFF));

    uint16_t high = 0;
    uint16_t low = 0;
    DataConversion::splitUint32ToUint16(0xDEADBEEF, high, low);
    TEST_ASSERT_EQUAL_HEX16(0xDEAD, high);
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, low);
}

// ---------------------------------------------------------------------------
// float32
// ---------------------------------------------------------------------------

static void test_merge_split_float32(void)
{
    // 30.0f == 0x41F00000
    TEST_ASSERT_TRUE(sameBits(30.0f, DataConversion::mergeUint16ToFloat32(0x41F0, 0x0000)));
    // 1.0f == 0x3F800000
    TEST_ASSERT_TRUE(sameBits(1.0f, DataConversion::mergeUint16ToFloat32(0x3F80, 0x0000)));
    // -0.0f == 0x80000000 (mismo patron que 0.0f invertido)
    TEST_ASSERT_TRUE(sameBits(-0.0f, DataConversion::mergeUint16ToFloat32(0x8000, 0x0000)));

    uint16_t high = 0;
    uint16_t low = 0;
    DataConversion::splitFloat32ToUint16(30.0f, high, low);
    TEST_ASSERT_EQUAL_HEX16(0x41F0, high);
    TEST_ASSERT_EQUAL_HEX16(0x0000, low);

    DataConversion::splitFloat32ToUint16(-0.0f, high, low);
    TEST_ASSERT_EQUAL_HEX16(0x8000, high);
    TEST_ASSERT_EQUAL_HEX16(0x0000, low);
}

static void test_float32_round_trip(void)
{
    const float values[] = {0.0f, 1.0f, -1.0f, 30.0f, 3.14159265f, -1234.5678f, 1e-30f, 1e30f};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        uint16_t high = 0;
        uint16_t low = 0;
        DataConversion::splitFloat32ToUint16(values[i], high, low);
        TEST_ASSERT_TRUE(sameBits(values[i], DataConversion::mergeUint16ToFloat32(high, low)));
    }
}

// ---------------------------------------------------------------------------
// int64 / uint64
// ---------------------------------------------------------------------------

static void test_merge_split_int64(void)
{
    TEST_ASSERT_EQUAL_INT64(0, DataConversion::mergeUint16ToInt64(0, 0, 0, 0));
    TEST_ASSERT_EQUAL_INT64(-1, DataConversion::mergeUint16ToInt64(0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF));
    TEST_ASSERT_EQUAL_INT64(INT64_MIN, DataConversion::mergeUint16ToInt64(0x8000, 0, 0, 0));
    TEST_ASSERT_EQUAL_INT64(INT64_MAX, DataConversion::mergeUint16ToInt64(0x7FFF, 0xFFFF, 0xFFFF, 0xFFFF));

    uint16_t p1 = 0;
    uint16_t p2 = 0;
    uint16_t p3 = 0;
    uint16_t p4 = 0;
    DataConversion::splitInt64ToUint16(-1, p1, p2, p3, p4);
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, p1);
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, p2);
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, p3);
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, p4);

    DataConversion::splitInt64ToUint16(INT64_MIN, p1, p2, p3, p4);
    TEST_ASSERT_EQUAL_HEX16(0x8000, p1);
    TEST_ASSERT_EQUAL_HEX16(0x0000, p2);
    TEST_ASSERT_EQUAL_HEX16(0x0000, p3);
    TEST_ASSERT_EQUAL_HEX16(0x0000, p4);
}

static void test_int64_round_trip(void)
{
    const int64_t values[] = {0, 1, -1, 1234567890123LL, -1234567890123LL,
                              INT64_MAX, INT64_MIN, -9223372036854775807LL};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        uint16_t p1 = 0;
        uint16_t p2 = 0;
        uint16_t p3 = 0;
        uint16_t p4 = 0;
        DataConversion::splitInt64ToUint16(values[i], p1, p2, p3, p4);
        TEST_ASSERT_EQUAL_INT64(values[i], DataConversion::mergeUint16ToInt64(p1, p2, p3, p4));
    }
}

static void test_merge_split_uint64(void)
{
    TEST_ASSERT_EQUAL_HEX64(0xDEADBEEFCAFEBABEULL,
                            DataConversion::mergeUint16ToUint64(0xDEAD, 0xBEEF, 0xCAFE, 0xBABE));

    uint16_t p1 = 0;
    uint16_t p2 = 0;
    uint16_t p3 = 0;
    uint16_t p4 = 0;
    DataConversion::splitUint64ToUint16(0xDEADBEEFCAFEBABEULL, p1, p2, p3, p4);
    TEST_ASSERT_EQUAL_HEX16(0xDEAD, p1);
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, p2);
    TEST_ASSERT_EQUAL_HEX16(0xCAFE, p3);
    TEST_ASSERT_EQUAL_HEX16(0xBABE, p4);
}

// ---------------------------------------------------------------------------
// double
// ---------------------------------------------------------------------------

static void test_double_bytes(void)
{
    TEST_ASSERT_EQUAL_UINT8(sizeof(double), DataConversion::doubleBytes());
}

static void test_double_round_trip(void)
{
    // En AVR `double` es de 4 bytes y no puede representar 1e-300 ni 1e300:
    // se dejan solo en las plataformas con double de 64 bits.
#if defined(__AVR__)
    const double values[] = {0.0, 1.0, -1.0, 3.141592653589793, -2.5};
#else
    const double values[] = {0.0, 1.0, -1.0, 3.141592653589793, -2.5, 1e-300, 1e300};
#endif
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        uint16_t p1 = 0;
        uint16_t p2 = 0;
        uint16_t p3 = 0;
        uint16_t p4 = 0;
        DataConversion::splitDoubleToUint16(values[i], p1, p2, p3, p4);
        const double restored = DataConversion::mergeUint16ToDouble(p1, p2, p3, p4);
        TEST_ASSERT_TRUE(sameBits(values[i], restored));
    }
}

static void test_double_avr_layout(void)
{
    // En AVR (double de 4 bytes) las dos palabras altas deben quedar en cero;
    // en plataformas de 64 bits la palabra 1 es el exponente y el signo.
    uint16_t p1 = 0;
    uint16_t p2 = 0;
    uint16_t p3 = 0;
    uint16_t p4 = 0;
    DataConversion::splitDoubleToUint16(1.0, p1, p2, p3, p4);

    if (DataConversion::doubleBytes() == 4) {
        TEST_ASSERT_EQUAL_HEX16(0x0000, p1);
        TEST_ASSERT_EQUAL_HEX16(0x0000, p2);
        // 1.0 como float32 es 0x3F800000
        TEST_ASSERT_EQUAL_HEX16(0x3F80, p3);
        TEST_ASSERT_EQUAL_HEX16(0x0000, p4);
    } else {
        // 1.0 como double es 0x3FF0000000000000
        TEST_ASSERT_EQUAL_HEX16(0x3FF0, p1);
        TEST_ASSERT_EQUAL_HEX16(0x0000, p2);
        TEST_ASSERT_EQUAL_HEX16(0x0000, p3);
        TEST_ASSERT_EQUAL_HEX16(0x0000, p4);
    }
}

// ---------------------------------------------------------------------------
// bits
// ---------------------------------------------------------------------------

static void test_bit_operations(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x0001, DataConversion::setBit(0x0000, 0));
    TEST_ASSERT_EQUAL_HEX16(0x0080, DataConversion::setBit(0x0000, 7));
    // bit 15 es el caso que la version anterior evaluaba como 1 << 15 con int
    // de 16 bits (comportamiento indefinido en AVR).
    TEST_ASSERT_EQUAL_HEX16(0x8000, DataConversion::setBit(0x0000, 15));
    TEST_ASSERT_EQUAL_HEX16(0x8001, DataConversion::setBit(0x8001, 0));

    TEST_ASSERT_EQUAL_HEX16(0x7FFF, DataConversion::clearBit(0xFFFF, 15));
    TEST_ASSERT_EQUAL_HEX16(0xFF7F, DataConversion::clearBit(0xFFFF, 7));
    TEST_ASSERT_EQUAL_HEX16(0xFFFE, DataConversion::clearBit(0xFFFF, 0));

    TEST_ASSERT_EQUAL_HEX16(0x8000, DataConversion::toggleBit(0x0000, 15));
    TEST_ASSERT_EQUAL_HEX16(0x0000, DataConversion::toggleBit(0x8000, 15));
    TEST_ASSERT_EQUAL_HEX16(0x0002, DataConversion::toggleBit(0x0000, 1));

    TEST_ASSERT_TRUE(DataConversion::readBit(0x8000, 15));
    TEST_ASSERT_FALSE(DataConversion::readBit(0x7FFF, 15));
    TEST_ASSERT_TRUE(DataConversion::readBit(0x0001, 0));
    TEST_ASSERT_FALSE(DataConversion::readBit(0x0000, 0));
    TEST_ASSERT_TRUE(DataConversion::readBit(0x0080, 7));
}

static void test_bit_out_of_range(void)
{
    // Fuera de rango: no debe tocar el valor ni leer memoria invalida.
    TEST_ASSERT_EQUAL_HEX16(0x1234, DataConversion::setBit(0x1234, 16));
    TEST_ASSERT_EQUAL_HEX16(0x1234, DataConversion::clearBit(0x1234, 16));
    TEST_ASSERT_EQUAL_HEX16(0x1234, DataConversion::toggleBit(0x1234, 16));
    TEST_ASSERT_FALSE(DataConversion::readBit(0x1234, 16));

    TEST_ASSERT_EQUAL_HEX16(0x1234, DataConversion::setBit(0x1234, 255));
    TEST_ASSERT_EQUAL_HEX16(0x1234, DataConversion::clearBit(0x1234, 255));
    TEST_ASSERT_EQUAL_HEX16(0x1234, DataConversion::toggleBit(0x1234, 255));
    TEST_ASSERT_FALSE(DataConversion::readBit(0x1234, 255));
}

static void test_all_bit_positions(void)
{
    // Recorre las 16 posiciones: cubre los 16 desplazamientos posibles.
    for (uint8_t bit = 0; bit < 16; ++bit) {
        const uint16_t mask = (uint16_t)((uint16_t)1u << bit);
        TEST_ASSERT_EQUAL_HEX16(mask, DataConversion::setBit(0x0000, bit));
        TEST_ASSERT_EQUAL_HEX16(0x0000, DataConversion::clearBit(mask, bit));
        TEST_ASSERT_TRUE(DataConversion::readBit(mask, bit));
        TEST_ASSERT_EQUAL_HEX16(0x0000, DataConversion::toggleBit(mask, bit));
        TEST_ASSERT_EQUAL_HEX16(mask, DataConversion::toggleBit(0x0000, bit));
    }
}

// ---------------------------------------------------------------------------

static void runAllTests()
{
    UNITY_BEGIN();

    RUN_TEST(test_merge_split_int8);
    RUN_TEST(test_merge_split_uint8);
    RUN_TEST(test_merge_split_int32);
    RUN_TEST(test_split_int32);
    RUN_TEST(test_int32_round_trip);
    RUN_TEST(test_merge_split_uint32);
    RUN_TEST(test_merge_split_float32);
    RUN_TEST(test_float32_round_trip);
    RUN_TEST(test_merge_split_int64);
    RUN_TEST(test_int64_round_trip);
    RUN_TEST(test_merge_split_uint64);
    RUN_TEST(test_double_bytes);
    RUN_TEST(test_double_round_trip);
    RUN_TEST(test_double_avr_layout);
    RUN_TEST(test_bit_operations);
    RUN_TEST(test_bit_out_of_range);
    RUN_TEST(test_all_bit_positions);

    UNITY_END();
}

#if defined(ARDUINO)
// En placa, PlatformIO espera setup()/loop() en lugar de main().
void setup()
{
    delay(1000); // margen para que el monitor serie se conecte
    runAllTests();
}

void loop() {}
#else
int main(int, char **)
{
    runAllTests();
    return 0;
}
#endif
