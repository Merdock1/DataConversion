#include <float.h>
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
// Orden de registros
// ---------------------------------------------------------------------------

// Replica ElemGroup.GetElemVal del driver Modbus de RapidScada: toma los bytes
// tal como viajan por el cable (cada registro MSB primero), aplica la
// permutacion `byteOrder` y los interpreta en little-endian, como hace
// BitConverter en el servidor.
static uint64_t rapidScadaRead(const uint16_t *words, uint8_t wordCount, const char *byteOrder)
{
    uint8_t wire[8];
    for (uint8_t i = 0; i < wordCount; ++i) {
        wire[2 * i] = (uint8_t)(words[i] >> 8);
        wire[2 * i + 1] = (uint8_t)(words[i] & 0xFFu);
    }

    const uint8_t count = (uint8_t)(wordCount * 2);
    uint64_t value = 0;
    for (uint8_t i = 0; i < count; ++i) {
        const uint8_t source = (uint8_t)(byteOrder[i] - '0');
        value |= (uint64_t)wire[source] << (8 * i);
    }
    return value;
}

static void test_bool_helpers(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x0001, DataConversion::mergeBoolToUint16(true));
    TEST_ASSERT_EQUAL_HEX16(0x0000, DataConversion::mergeBoolToUint16(false));
    TEST_ASSERT_TRUE(DataConversion::splitUint16ToBool(0x0001));
    TEST_ASSERT_TRUE(DataConversion::splitUint16ToBool(0xFF00));
    TEST_ASSERT_FALSE(DataConversion::splitUint16ToBool(0x0000));
}

static void test_order_32bit_layouts(void)
{
    const uint32_t value = 0x12345678u;
    uint16_t w1 = 0;
    uint16_t w2 = 0;

    DataConversion::splitUint32ToUint16(value, w1, w2, DataConversion::Order::ABCD);
    TEST_ASSERT_EQUAL_HEX16(0x1234, w1);
    TEST_ASSERT_EQUAL_HEX16(0x5678, w2);

    DataConversion::splitUint32ToUint16(value, w1, w2, DataConversion::Order::CDAB);
    TEST_ASSERT_EQUAL_HEX16(0x5678, w1);
    TEST_ASSERT_EQUAL_HEX16(0x1234, w2);

    DataConversion::splitUint32ToUint16(value, w1, w2, DataConversion::Order::BADC);
    TEST_ASSERT_EQUAL_HEX16(0x3412, w1);
    TEST_ASSERT_EQUAL_HEX16(0x7856, w2);

    DataConversion::splitUint32ToUint16(value, w1, w2, DataConversion::Order::DCBA);
    TEST_ASSERT_EQUAL_HEX16(0x7856, w1);
    TEST_ASSERT_EQUAL_HEX16(0x3412, w2);
}

static void test_order_64bit_layouts(void)
{
    const uint64_t value = 0x123456789ABCDEF0ULL;
    uint16_t w[4];

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::ABCD);
    TEST_ASSERT_EQUAL_HEX16(0x1234, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x5678, w[1]);
    TEST_ASSERT_EQUAL_HEX16(0x9ABC, w[2]);
    TEST_ASSERT_EQUAL_HEX16(0xDEF0, w[3]);

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::CDAB);
    TEST_ASSERT_EQUAL_HEX16(0xDEF0, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x9ABC, w[1]);
    TEST_ASSERT_EQUAL_HEX16(0x5678, w[2]);
    TEST_ASSERT_EQUAL_HEX16(0x1234, w[3]);

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::BADC);
    TEST_ASSERT_EQUAL_HEX16(0x3412, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x7856, w[1]);
    TEST_ASSERT_EQUAL_HEX16(0xBC9A, w[2]);
    TEST_ASSERT_EQUAL_HEX16(0xF0DE, w[3]);

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::DCBA);
    TEST_ASSERT_EQUAL_HEX16(0xF0DE, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0xBC9A, w[1]);
    TEST_ASSERT_EQUAL_HEX16(0x7856, w[2]);
    TEST_ASSERT_EQUAL_HEX16(0x3412, w[3]);
}

static void test_order_round_trip_32bit(void)
{
    const uint32_t values[] = {0u, 1u, 0x12345678u, 0xFFFFFFFFu, 0x80000000u};
    const DataConversion::Order orders[] = {DataConversion::Order::ABCD, DataConversion::Order::CDAB,
                                            DataConversion::Order::BADC, DataConversion::Order::DCBA};
    for (uint8_t o = 0; o < 4; ++o) {
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            uint16_t w1 = 0;
            uint16_t w2 = 0;
            DataConversion::splitUint32ToUint16(values[i], w1, w2, orders[o]);
            TEST_ASSERT_EQUAL_HEX32(values[i], DataConversion::mergeUint16ToUint32(w1, w2, orders[o]));
        }
    }
}

static void test_order_round_trip_64bit(void)
{
    const uint64_t values[] = {0u, 1u, 0x123456789ABCDEF0ULL, 0xFFFFFFFFFFFFFFFFULL};
    const DataConversion::Order orders[] = {DataConversion::Order::ABCD, DataConversion::Order::CDAB,
                                            DataConversion::Order::BADC, DataConversion::Order::DCBA};
    for (uint8_t o = 0; o < 4; ++o) {
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            uint16_t w[4];
            DataConversion::splitUint64ToUint16(values[i], w[0], w[1], w[2], w[3], orders[o]);
            TEST_ASSERT_EQUAL_HEX64(values[i],
                                    DataConversion::mergeUint16ToUint64(w[0], w[1], w[2], w[3], orders[o]));
        }
    }
}

// La prueba de fuego: lo que envia la libreria, leido por RapidScada con el
// byteOrder documentado, tiene que devolver el mismo valor.
static void test_rapidscada_compatibility_32bit(void)
{
    const uint32_t value = 0x12345678u;
    uint16_t w[2];

    DataConversion::splitUint32ToUint16(value, w[0], w[1], DataConversion::Order::ABCD);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 2, "3210"));

    DataConversion::splitUint32ToUint16(value, w[0], w[1], DataConversion::Order::CDAB);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 2, "1032"));

    DataConversion::splitUint32ToUint16(value, w[0], w[1], DataConversion::Order::BADC);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 2, "2301"));

    DataConversion::splitUint32ToUint16(value, w[0], w[1], DataConversion::Order::DCBA);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 2, "0123"));
}

static void test_rapidscada_compatibility_64bit(void)
{
    const uint64_t value = 0x123456789ABCDEF0ULL;
    uint16_t w[4];

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::ABCD);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 4, "76543210"));

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::CDAB);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 4, "10325476"));

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::BADC);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 4, "67452301"));

    DataConversion::splitUint64ToUint16(value, w[0], w[1], w[2], w[3], DataConversion::Order::DCBA);
    TEST_ASSERT_EQUAL_HEX64(value, rapidScadaRead(w, 4, "01234567"));
}


// ---------------------------------------------------------------------------
// Cadenas ASCII
// ---------------------------------------------------------------------------

static void test_string_round_trip(void)
{
    uint16_t w[4];
    char out[16];

    // Dos caracteres por registro, el primero en el byte alto.
    const size_t packed = DataConversion::splitStringToUint16("AB", w, 4);
    TEST_ASSERT_EQUAL_size_t(2, packed);
    TEST_ASSERT_EQUAL_HEX16(0x4142, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, w[1]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, w[2]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, w[3]);

    TEST_ASSERT_EQUAL_size_t(2, DataConversion::mergeUint16ToString(w, 4, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("AB", out);

    // Longitud impar: el ultimo registro queda con el byte bajo en cero.
    DataConversion::splitStringToUint16("ABC", w, 2);
    TEST_ASSERT_EQUAL_HEX16(0x4142, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x4300, w[1]);
    DataConversion::mergeUint16ToString(w, 2, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("ABC", out);

    // La cadena completa ocupa exactamente los registros.
    DataConversion::splitStringToUint16("ABCD", w, 2);
    TEST_ASSERT_EQUAL_HEX16(0x4142, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x4344, w[1]);
}

static void test_string_truncation(void)
{
    uint16_t w[2];
    char out[8];

    // "ABCDE" no entra en 2 registros: se trunca a "ABCD".
    TEST_ASSERT_EQUAL_size_t(4, DataConversion::splitStringToUint16("ABCDE", w, 2));
    DataConversion::mergeUint16ToString(w, 2, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("ABCD", out);

    // Destino demasiado chico: se respeta el terminador.
    DataConversion::splitStringToUint16("ABCD", w, 2);
    TEST_ASSERT_EQUAL_size_t(2, DataConversion::mergeUint16ToString(w, 2, out, 3));
    TEST_ASSERT_EQUAL_STRING("AB", out);
}

static void test_string_edge_cases(void)
{
    uint16_t w[2] = {0xFFFF, 0xFFFF};
    char out[4] = {'x', 'x', 'x', 'x'};

    // Cadena vacia: todo queda en cero.
    TEST_ASSERT_EQUAL_size_t(0, DataConversion::splitStringToUint16("", w, 2));
    TEST_ASSERT_EQUAL_HEX16(0x0000, w[0]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, w[1]);
    TEST_ASSERT_EQUAL_size_t(0, DataConversion::mergeUint16ToString(w, 2, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("", out);

    // Punteros nulos: no se accede a memoria invalida.
    TEST_ASSERT_EQUAL_size_t(0, DataConversion::splitStringToUint16(nullptr, w, 2));
    TEST_ASSERT_EQUAL_size_t(0, DataConversion::mergeUint16ToString(nullptr, 2, out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("", out);

    // Destino nulo o de tamano cero.
    TEST_ASSERT_EQUAL_size_t(0, DataConversion::mergeUint16ToString(w, 2, nullptr, 4));
    TEST_ASSERT_EQUAL_size_t(0, DataConversion::mergeUint16ToString(w, 2, out, 0));
}


// ---------------------------------------------------------------------------
// 16 estados de 1 bit dentro de un registro
// ---------------------------------------------------------------------------

static void test_bool_array_pack(void)
{
    const bool estados[4] = {true, false, true, true};

    // bit 0 = primer estado
    TEST_ASSERT_EQUAL_HEX16(0x000D, DataConversion::mergeBoolsToUint16(estados, 4));

    bool todos[16];
    for (uint8_t i = 0; i < 16; ++i) {
        todos[i] = true;
    }
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, DataConversion::mergeBoolsToUint16(todos, 16));

    for (uint8_t i = 0; i < 16; ++i) {
        todos[i] = false;
    }
    todos[15] = true;
    TEST_ASSERT_EQUAL_HEX16(0x8000, DataConversion::mergeBoolsToUint16(todos, 16));
}

static void test_bool_array_unpack(void)
{
    bool estados[16];
    DataConversion::splitUint16ToBools(0x000D, estados, 16);

    TEST_ASSERT_TRUE(estados[0]);
    TEST_ASSERT_FALSE(estados[1]);
    TEST_ASSERT_TRUE(estados[2]);
    TEST_ASSERT_TRUE(estados[3]);
    TEST_ASSERT_FALSE(estados[4]);
    TEST_ASSERT_FALSE(estados[15]);

    DataConversion::splitUint16ToBools(0x8000, estados, 16);
    TEST_ASSERT_FALSE(estados[14]);
    TEST_ASSERT_TRUE(estados[15]);
}

static void test_bool_array_round_trip(void)
{
    bool original[16];
    bool leido[16];
    for (uint8_t i = 0; i < 16; ++i) {
        original[i] = ((i * 7u) % 3u) == 0; // patron irregular
    }

    const uint16_t word = DataConversion::mergeBoolsToUint16(original, 16);
    DataConversion::splitUint16ToBools(word, leido, 16);

    for (uint8_t i = 0; i < 16; ++i) {
        TEST_ASSERT_EQUAL(original[i], leido[i]);
    }
}

static void test_bool_array_limits(void)
{
    bool estados[20] = {false};
    estados[0] = true;
    estados[19] = true;

    // count = 0 no toca nada
    TEST_ASSERT_EQUAL_HEX16(0x0000, DataConversion::mergeBoolsToUint16(estados, 0));

    // count > 16 se recorta a 16: el bit 19 no debe aparecer
    TEST_ASSERT_EQUAL_HEX16(0x0001, DataConversion::mergeBoolsToUint16(estados, 20));

    // punteros nulos no rompen
    TEST_ASSERT_EQUAL_HEX16(0x0000, DataConversion::mergeBoolsToUint16(nullptr, 16));
    DataConversion::splitUint16ToBools(0xFFFF, nullptr, 16);
}


// ---------------------------------------------------------------------------
// Valores especiales de punto flotante
// ---------------------------------------------------------------------------

static void test_float_special_values(void)
{
    // NaN, +infinito y -infinito por patron de bits, sin depender de <limits>.
    const float nanValue = DataConversion::mergeUint16ToFloat32(0x7FC0, 0x0000);
    const float positiveInf = DataConversion::mergeUint16ToFloat32(0x7F80, 0x0000);
    const float negativeInf = DataConversion::mergeUint16ToFloat32(0xFF80, 0x0000);

    TEST_ASSERT_TRUE(nanValue != nanValue);   // NaN no es igual a si mismo
    TEST_ASSERT_TRUE(positiveInf > 3.0e38f);
    TEST_ASSERT_TRUE(negativeInf < -3.0e38f);

    uint16_t high = 0;
    uint16_t low = 0;
    DataConversion::splitFloat32ToUint16(nanValue, high, low);
    TEST_ASSERT_EQUAL_HEX16(0x7FC0, high);
    TEST_ASSERT_EQUAL_HEX16(0x0000, low);
    TEST_ASSERT_TRUE(sameBits(nanValue, DataConversion::mergeUint16ToFloat32(high, low)));

    DataConversion::splitFloat32ToUint16(negativeInf, high, low);
    TEST_ASSERT_TRUE(sameBits(negativeInf, DataConversion::mergeUint16ToFloat32(high, low)));
}

// ---------------------------------------------------------------------------
// Orden de registros en el resto de los tipos
// ---------------------------------------------------------------------------

static const DataConversion::Order ALL_ORDERS[] = {
    DataConversion::Order::ABCD, DataConversion::Order::CDAB,
    DataConversion::Order::BADC, DataConversion::Order::DCBA};

static void test_order_int32_round_trip(void)
{
    const int32_t values[] = {0, -1, INT32_MIN, INT32_MAX, 123456789};
    for (uint8_t o = 0; o < 4; ++o) {
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            uint16_t high = 0;
            uint16_t low = 0;
            DataConversion::splitInt32ToUint16(values[i], high, low, ALL_ORDERS[o]);
            TEST_ASSERT_EQUAL_INT32(values[i],
                                    DataConversion::mergeUint16ToInt32(high, low, ALL_ORDERS[o]));
        }
    }
}

static void test_order_int64_round_trip(void)
{
    const int64_t values[] = {0, -1, INT64_MIN, INT64_MAX, -1234567890123LL};
    for (uint8_t o = 0; o < 4; ++o) {
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            uint16_t w[4];
            DataConversion::splitInt64ToUint16(values[i], w[0], w[1], w[2], w[3], ALL_ORDERS[o]);
            TEST_ASSERT_EQUAL_INT64(values[i],
                                    DataConversion::mergeUint16ToInt64(w[0], w[1], w[2], w[3], ALL_ORDERS[o]));
        }
    }
}

static void test_order_float32_round_trip(void)
{
    const float values[] = {0.0f, 1.0f, -1.0f, 30.0f, 3.14159265f};
    for (uint8_t o = 0; o < 4; ++o) {
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            uint16_t high = 0;
            uint16_t low = 0;
            DataConversion::splitFloat32ToUint16(values[i], high, low, ALL_ORDERS[o]);
            TEST_ASSERT_TRUE(sameBits(values[i],
                                      DataConversion::mergeUint16ToFloat32(high, low, ALL_ORDERS[o])));
        }
    }
}

static void test_order_double_round_trip(void)
{
    const double values[] = {0.0, 1.0, -2.5, 3.141592653589793};
    for (uint8_t o = 0; o < 4; ++o) {
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            uint16_t w[4];
            DataConversion::splitDoubleToUint16(values[i], w[0], w[1], w[2], w[3], ALL_ORDERS[o]);
            TEST_ASSERT_TRUE(sameBits(values[i],
                                      DataConversion::mergeUint16ToDouble(w[0], w[1], w[2], w[3], ALL_ORDERS[o])));
        }
    }
}

// ---------------------------------------------------------------------------
// Limite de 16 estados
// ---------------------------------------------------------------------------

static void test_bool_array_count_limit(void)
{
    bool in[20];
    for (uint8_t i = 0; i < 20; ++i) in[i] = true;
    // count > 16 se recorta: las posiciones 16..19 no entran.
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, DataConversion::mergeBoolsToUint16(in, 20));

    bool out[20];
    for (uint8_t i = 0; i < 20; ++i) out[i] = false;
    DataConversion::splitUint16ToBools(0xFFFF, out, 20);
    for (uint8_t i = 0; i < 16; ++i) TEST_ASSERT_TRUE(out[i]);
    for (uint8_t i = 16; i < 20; ++i) TEST_ASSERT_FALSE(out[i]); // no se escriben
}

#if defined(DATACONVERSION_TEST_HOST)
// ---------------------------------------------------------------------------
// Regresion de 1.5.2: cadenas de mas de 65535 caracteres (solo en la PC)
// ---------------------------------------------------------------------------

static void test_string_long(void)
{
    static char text[70000];
    static uint16_t words[35000];
    static char back[70000];

    for (size_t i = 0; i < sizeof(text) - 1; ++i) text[i] = (char)('A' + (i % 26));
    text[sizeof(text) - 1] = '\0';

    const size_t packed = DataConversion::splitStringToUint16(text, words, 35000);
    TEST_ASSERT_EQUAL_size_t(69999, packed);

    const size_t restored = DataConversion::mergeUint16ToString(words, 35000, back, sizeof(back));
    TEST_ASSERT_EQUAL_size_t(69999, restored);
    TEST_ASSERT_EQUAL_STRING(text, back);
}
#endif


// ---------------------------------------------------------------------------
// Sobrecargas sobre un array de registros
// ---------------------------------------------------------------------------

static void test_array_overloads_32bit(void)
{
    const uint32_t value = 0xDEADBEEFu;
    uint16_t words[2];
    DataConversion::splitUint32ToUint16(value, words, DataConversion::Order::CDAB);
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, words[0]);
    TEST_ASSERT_EQUAL_HEX16(0xDEAD, words[1]);
    TEST_ASSERT_EQUAL_HEX32(value, DataConversion::mergeUint16ToUint32(words, DataConversion::Order::CDAB));

    // El array y la version por referencia deben dar lo mismo.
    uint16_t high = 0;
    uint16_t low = 0;
    DataConversion::splitUint32ToUint16(value, high, low, DataConversion::Order::CDAB);
    TEST_ASSERT_EQUAL_HEX16(high, words[0]);
    TEST_ASSERT_EQUAL_HEX16(low, words[1]);
}

static void test_array_overloads_64bit(void)
{
    const uint64_t value64 = 0x0123456789ABCDEFULL;
    uint16_t words64[4];
    DataConversion::splitUint64ToUint16(value64, words64);
    TEST_ASSERT_EQUAL_HEX64(value64, DataConversion::mergeUint16ToUint64(words64));

    const double valueDouble = 2.5;
    uint16_t wordsDouble[4];
    DataConversion::splitDoubleToUint16(valueDouble, wordsDouble, DataConversion::Order::DCBA);
    TEST_ASSERT_TRUE(sameBits(valueDouble,
                              DataConversion::mergeUint16ToDouble(wordsDouble, DataConversion::Order::DCBA)));

    const float valueFloat = -3.5f;
    uint16_t wordsFloat[2];
    DataConversion::splitFloat32ToUint16(valueFloat, wordsFloat, DataConversion::Order::BADC);
    TEST_ASSERT_TRUE(sameBits(valueFloat,
                              DataConversion::mergeUint16ToFloat32(wordsFloat, DataConversion::Order::BADC)));

    const int32_t valueI32 = INT32_MIN;
    uint16_t wordsI32[2];
    DataConversion::splitInt32ToUint16(valueI32, wordsI32);
    TEST_ASSERT_EQUAL_INT32(valueI32, DataConversion::mergeUint16ToInt32(wordsI32));

    const int64_t valueI64 = INT64_MIN;
    uint16_t wordsI64[4];
    DataConversion::splitInt64ToUint16(valueI64, wordsI64);
    TEST_ASSERT_EQUAL_INT64(valueI64, DataConversion::mergeUint16ToInt64(wordsI64));
}

static void test_array_null_pointers(void)
{
    TEST_ASSERT_EQUAL_HEX32(0, DataConversion::mergeUint16ToUint32(nullptr));
    TEST_ASSERT_EQUAL_HEX64(0, DataConversion::mergeUint16ToUint64(nullptr));
    TEST_ASSERT_EQUAL_INT32(0, DataConversion::mergeUint16ToInt32(nullptr));
    TEST_ASSERT_EQUAL_INT64(0, DataConversion::mergeUint16ToInt64(nullptr));
    TEST_ASSERT_TRUE(DataConversion::mergeUint16ToFloat32(nullptr) == 0.0f);
    TEST_ASSERT_TRUE(DataConversion::mergeUint16ToDouble(nullptr) == 0.0);

    DataConversion::splitUint32ToUint16(1u, nullptr);     // no debe romper
    DataConversion::splitInt32ToUint16(-1, nullptr);
    DataConversion::splitFloat32ToUint16(1.0f, nullptr);
    DataConversion::splitUint64ToUint16(1ull, nullptr);
    DataConversion::splitInt64ToUint16(-1ll, nullptr);
    DataConversion::splitDoubleToUint16(1.0, nullptr);
}


static void test_double_special_values(void)
{
#if defined(DBL_MANT_DIG) && (DBL_MANT_DIG == 53)
    const double nanValue = DataConversion::mergeUint16ToDouble(0x7FF8, 0x0000, 0x0000, 0x0000);
    const double positiveInf = DataConversion::mergeUint16ToDouble(0x7FF0, 0x0000, 0x0000, 0x0000);
    const double negativeInf = DataConversion::mergeUint16ToDouble(0xFFF0, 0x0000, 0x0000, 0x0000);

    TEST_ASSERT_TRUE(nanValue != nanValue);
    TEST_ASSERT_TRUE(positiveInf > DBL_MAX);
    TEST_ASSERT_TRUE(negativeInf < -DBL_MAX);

    uint16_t words[4];
    DataConversion::splitDoubleToUint16(nanValue, words[0], words[1], words[2], words[3]);
    TEST_ASSERT_EQUAL_HEX16(0x7FF8, words[0]);
    TEST_ASSERT_TRUE(sameBits(nanValue,
                              DataConversion::mergeUint16ToDouble(words[0], words[1], words[2], words[3])));

    DataConversion::splitDoubleToUint16(negativeInf, words[0], words[1], words[2], words[3]);
    TEST_ASSERT_EQUAL_HEX16(0xFFF0, words[0]);
    TEST_ASSERT_TRUE(sameBits(negativeInf,
                              DataConversion::mergeUint16ToDouble(words[0], words[1], words[2], words[3])));
#else
    // AVR: double es de 32 bits, estos patrones no son representables.
    TEST_IGNORE_MESSAGE("double is not IEEE 754 binary64 on this platform");
#endif
}

static int runAllTests()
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
    RUN_TEST(test_bool_helpers);
    RUN_TEST(test_order_32bit_layouts);
    RUN_TEST(test_order_64bit_layouts);
    RUN_TEST(test_order_round_trip_32bit);
    RUN_TEST(test_order_round_trip_64bit);
    RUN_TEST(test_rapidscada_compatibility_32bit);
    RUN_TEST(test_rapidscada_compatibility_64bit);
    RUN_TEST(test_float_special_values);
    RUN_TEST(test_double_special_values);
    RUN_TEST(test_order_int32_round_trip);
    RUN_TEST(test_order_int64_round_trip);
    RUN_TEST(test_order_float32_round_trip);
    RUN_TEST(test_order_double_round_trip);
    RUN_TEST(test_bool_array_count_limit);
    RUN_TEST(test_array_overloads_32bit);
    RUN_TEST(test_array_overloads_64bit);
    RUN_TEST(test_array_null_pointers);
    RUN_TEST(test_string_round_trip);
    RUN_TEST(test_string_truncation);
    RUN_TEST(test_string_edge_cases);
#if defined(DATACONVERSION_TEST_HOST)
    RUN_TEST(test_string_long);
#endif
    RUN_TEST(test_bool_array_pack);
    RUN_TEST(test_bool_array_unpack);
    RUN_TEST(test_bool_array_round_trip);
    RUN_TEST(test_bool_array_limits);

    return UNITY_END();
}

#if defined(ARDUINO)
// En placa, PlatformIO espera setup()/loop() en lugar de main().
void setup()
{
    delay(1000); // margen para que el monitor serie se conecte
    (void)runAllTests(); // en placa el resultado se ve por el monitor serie
}

void loop() {}
#else
int main(int, char **)
{
    return runAllTests(); // el codigo de salida es la cantidad de fallos
}
#endif
