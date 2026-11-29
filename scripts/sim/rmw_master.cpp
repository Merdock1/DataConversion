// Maestro Modbus TCP minimo para probar DataConversion contra un esclavo real
// (o simulado en Python). Hace exactamente lo que no puede hacer un simple
// test unitario: manda las tramas por el cable y comprueba los bytes.
//
// Se compila en la PC:
//   g++ -std=gnu++17 -Wall -Wextra -I src src/DataConversion.cpp
//       scripts/sim/rmw_master.cpp -o /tmp/rmw_master
//
// Uso: ./rmw_master [host] [puerto]

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>

#include <DataConversion.h>

namespace {

int g_socket = -1;
uint16_t g_transaction = 0;

bool connectTo(const char *host, uint16_t port)
{
    g_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (g_socket < 0) {
        perror("socket");
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &address.sin_addr) != 1) {
        fprintf(stderr, "direccion invalida: %s\n", host);
        close(g_socket);
        g_socket = -1;
        return false;
    }
    if (connect(g_socket, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0) {
        perror("connect");
        close(g_socket);
        g_socket = -1;
        return false;
    }
    return true;
}

bool sendAll(const uint8_t *data, size_t length)
{
    size_t sent = 0;
    while (sent < length) {
        const ssize_t n = send(g_socket, data + sent, length - sent, 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool recvAll(uint8_t *data, size_t length)
{
    size_t got = 0;
    while (got < length) {
        const ssize_t n = recv(g_socket, data + got, length - got, 0);
        if (n <= 0) return false;
        got += static_cast<size_t>(n);
    }
    return true;
}

// Envia un PDU y devuelve el PDU de respuesta (sin el MBAP).
bool transact(const uint8_t *request, uint8_t requestLength, uint8_t *response, uint8_t &responseLength)
{
    // 7 bytes de MBAP + como maximo 253 de PDU = 260 del buffer.
    if (requestLength == 0 || requestLength > 253) return false;

    uint8_t frame[260];
    const uint16_t transaction = ++g_transaction;

    frame[0] = static_cast<uint8_t>(transaction >> 8);
    frame[1] = static_cast<uint8_t>(transaction & 0xFF);
    frame[2] = 0;  // protocolo
    frame[3] = 0;
    frame[4] = static_cast<uint8_t>((requestLength + 1) >> 8);
    frame[5] = static_cast<uint8_t>((requestLength + 1) & 0xFF);
    frame[6] = 1;  // unit id
    memcpy(frame + 7, request, requestLength);

    if (!sendAll(frame, static_cast<size_t>(requestLength) + 7)) return false;

    uint8_t header[7];
    if (!recvAll(header, sizeof(header))) return false;

    const uint16_t answerTransaction = static_cast<uint16_t>((header[0] << 8) | header[1]);
    const uint16_t protocolId = static_cast<uint16_t>((header[2] << 8) | header[3]);
    const uint16_t length = static_cast<uint16_t>((header[4] << 8) | header[5]);
    if (answerTransaction != transaction || protocolId != 0) return false;
    if (length < 2 || length > 254) return false;

    responseLength = static_cast<uint8_t>(length - 1);
    if (!recvAll(response, responseLength)) return false;

    // Excepcion Modbus: el bit alto del function code viene encendido.
    if (response[0] & 0x80) {
        if (responseLength >= 2) {
            fprintf(stderr, "modbus exception 0x%02X\n", response[1]);
        } else {
            fprintf(stderr, "modbus exception with a short response\n");
        }
        return false;
    }
    return true;
}

bool readHolding(uint16_t address, uint16_t *values, uint16_t count)
{
    // FC 03 admite de 1 a 125 registros por peticion.
    if (count == 0 || count > 125) return false;

    uint8_t request[5];
    request[0] = 0x03;
    request[1] = static_cast<uint8_t>(address >> 8);
    request[2] = static_cast<uint8_t>(address & 0xFF);
    request[3] = static_cast<uint8_t>(count >> 8);
    request[4] = static_cast<uint8_t>(count & 0xFF);

    uint8_t response[260];
    uint8_t length = 0;
    if (!transact(request, sizeof(request), response, length)) return false;
    // Primero el largo: response[1] solo tiene sentido si llego al menos 2 bytes.
    if (length < 2) return false;
    if (response[0] != 0x03) return false;
    if (response[1] != (uint8_t)(count * 2)) return false;
    if (length < (uint8_t)(2 + count * 2)) return false;

    for (uint16_t i = 0; i < count; ++i) {
        values[i] = static_cast<uint16_t>((response[2 + 2 * i] << 8) | response[3 + 2 * i]);
    }
    return true;
}

bool writeHolding(uint16_t address, uint16_t value)
{
    uint8_t request[5];
    request[0] = 0x06;
    request[1] = static_cast<uint8_t>(address >> 8);
    request[2] = static_cast<uint8_t>(address & 0xFF);
    request[3] = static_cast<uint8_t>(value >> 8);
    request[4] = static_cast<uint8_t>(value & 0xFF);

    uint8_t response[260];
    uint8_t length = 0;
    if (!transact(request, sizeof(request), response, length)) return false;
    // FC 06 responde con: funcion, direccion (2) y valor (2).
    if (response[0] != 0x06 || length != 5) return false;
    const uint16_t answerAddress = static_cast<uint16_t>((response[1] << 8) | response[2]);
    const uint16_t answerValue = static_cast<uint16_t>((response[3] << 8) | response[4]);
    return answerAddress == address && answerValue == value;
}

bool writeHoldingMultiple(uint16_t address, const uint16_t *values, uint16_t count)
{
    // FC 16 admite de 1 a 123 registros (246 bytes de datos).
    if (count == 0 || count > 123) return false;

    uint8_t request[260];
    request[0] = 0x10;
    request[1] = static_cast<uint8_t>(address >> 8);
    request[2] = static_cast<uint8_t>(address & 0xFF);
    request[3] = static_cast<uint8_t>(count >> 8);
    request[4] = static_cast<uint8_t>(count & 0xFF);
    request[5] = static_cast<uint8_t>(count * 2);
    for (uint16_t i = 0; i < count; ++i) {
        request[6 + 2 * i] = static_cast<uint8_t>(values[i] >> 8);
        request[7 + 2 * i] = static_cast<uint8_t>(values[i] & 0xFF);
    }

    uint8_t response[260];
    uint8_t length = 0;
    if (!transact(request, static_cast<uint8_t>(6 + count * 2), response, length)) return false;
    // FC 16 responde con: funcion, direccion inicial (2) y cantidad (2).
    if (response[0] != 0x10 || length != 5) return false;
    const uint16_t answerAddress = static_cast<uint16_t>((response[1] << 8) | response[2]);
    const uint16_t answerCount = static_cast<uint16_t>((response[3] << 8) | response[4]);
    return answerAddress == address && answerCount == count;
}

int g_failures = 0;

void check(const char *name, bool ok, const std::string &detail = "")
{
    printf("  %-46s %s%s%s\n", name, ok ? "OK" : "FALLA",
           detail.empty() ? "" : "   ", detail.c_str());
    if (!ok) ++g_failures;
}

} // namespace

int main(int argc, char **argv)
{
    const char *host = argc > 1 ? argv[1] : "127.0.0.1";
    const uint16_t port = argc > 2 ? static_cast<uint16_t>(atoi(argv[2])) : 15020;

    if (!connectTo(host, port)) return 1;

    printf("Maestro Modbus TCP contra %s:%u\n", host, port);
    printf("----------------------------------------\n");

    // --- 1) 16 estados en un registro: leer, modificar, escribir ----------
    printf("\n1) 16 estados de 1 bit en un HR (FC03 + FC06)\n");

    const uint16_t initial = 0x000A;  // estados 1 y 3 encendidos
    check("escribir valor inicial", writeHolding(100, initial), "0x000A");

    uint16_t value = 0;
    const bool readOk = readHolding(100, &value, 1);
    char detail[32];
    snprintf(detail, sizeof(detail), "leido 0x%04X", value);
    check("leer el registro", readOk && value == initial, detail);

    // Cambiar solo el estado 3, preservando el estado 1.
    const uint16_t modified = DataConversion::toggleBit(value, 3);
    check("toggleBit(3) sobre la copia", modified == 0x0002, "0x0002");

    check("escribir la palabra completa", writeHolding(100, modified));

    uint16_t readBack = 0;
    check("leer de vuelta 100", readHolding(100, &readBack, 1));
    check("leer de vuelta", readBack == 0x0002, "0x0002");
    check("estado 1 se conservo", DataConversion::readBit(readBack, 1));
    check("estado 3 quedo apagado", !DataConversion::readBit(readBack, 3));

    // --- 2) empaquetar 16 estados y escribirlos --------------------------
    printf("\n2) empaquetar 16 estados y escribirlos\n");

    bool states[16] = {false};
    states[0] = true;
    states[3] = true;
    states[15] = true;
    const uint16_t packed = DataConversion::mergeBoolsToUint16(states, 16);
    check("mergeBoolsToUint16", packed == 0x8009, "0x8009");

    check("FC06 con la palabra empaquetada", writeHolding(101, packed));
    uint16_t packedBack = 0;
    check("leer 101", readHolding(101, &packedBack, 1));
    bool unpacked[16];
    for (uint8_t i = 0; i < 16; ++i) {
        unpacked[i] = !states[i]; // valor opuesto, para que la comparacion signifique algo
    }
    DataConversion::splitUint16ToBools(packedBack, unpacked, 16);
    check("splitUint16ToBools devuelve los 16 estados",
          packedBack == packed && memcmp(states, unpacked, sizeof(states)) == 0);

    // --- 3) 32 bits con orden CDAB (FC16 multilpes registros) ------------
    printf("\n3) 32 bits con Order::CDAB (FC16)\n");

    const uint32_t reference = 0x12345678u;
    uint16_t words[2];
    DataConversion::splitUint32ToUint16(reference, words[0], words[1], DataConversion::Order::CDAB);
    check("split CDAB = LSW primero", words[0] == 0x5678 && words[1] == 0x1234);

    check("escribir 2 registros", writeHoldingMultiple(110, words, 2));

    uint16_t wire[2] = {0, 0};
    check("leer 110", readHolding(110, wire, 2));
    check("el cable lleva 0x5678 0x1234", wire[0] == 0x5678 && wire[1] == 0x1234);

    const uint32_t restored = DataConversion::mergeUint16ToUint32(wire[0], wire[1], DataConversion::Order::CDAB);
    check("merge CDAB reconstruye el valor", restored == reference, "0x12345678");

    // --- 4) 64 bits en 4 registros ---------------------------------------
    printf("\n4) 64 bits en 4 registros (FC16)\n");

    const uint64_t reference64 = 0xDEADBEEFCAFEBABEULL;
    uint16_t words64[4];
    DataConversion::splitUint64ToUint16(reference64, words64[0], words64[1], words64[2], words64[3]);
    check("escribir 4 registros", writeHoldingMultiple(120, words64, 4));

    uint16_t wire64[4] = {0, 0, 0, 0};
    check("leer 120", readHolding(120, wire64, 4));
    const uint64_t restored64 = DataConversion::mergeUint16ToUint64(wire64[0], wire64[1], wire64[2], wire64[3]);
    check("ida y vuelta de 64 bits", restored64 == reference64, "0xDEADBEEFCAFEBABE");

    // --- 5) cadena ASCII en 2 registros ----------------------------------
    printf("\n5) cadena ASCII en registros\n");

    uint16_t text[2];
    DataConversion::splitStringToUint16("SPRY", text, 2);
    check("splitStringToUint16", text[0] == 0x5350 && text[1] == 0x5259);
    check("escribir la cadena", writeHoldingMultiple(130, text, 2));

    uint16_t textWire[2] = {0, 0};
    check("leer 130", readHolding(130, textWire, 2));
    char textBack[8];
    DataConversion::mergeUint16ToString(textWire, 2, textBack, sizeof(textBack));
    check("mergeUint16ToString", std::string(textBack) == "SPRY", textBack);

    close(g_socket);

    printf("\n----------------------------------------\n");
    printf("%s\n", g_failures == 0 ? "TODO OK" : "HAY FALLAS");
    return g_failures == 0 ? 0 : 1;
}
