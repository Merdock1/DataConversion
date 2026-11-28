#!/usr/bin/env python3
"""Esclavo Modbus TCP minimo, sin dependencias, para probar DataConversion.

Mantiene 256 registros de retencion y responde las funciones:
  FC 03  leer registros de retencion
  FC 06  escribir un registro
  FC 16  escribir varios registros

Uso:
    python3 modbus_slave.py [puerto]

Arranca en 127.0.0.1:15020 por defecto. Pensado para pruebas locales.
"""

import socket
import struct
import sys

EX_ILLEGAL_FUNCTION = 0x01
EX_ILLEGAL_ADDRESS = 0x02
EX_ILLEGAL_VALUE = 0x03


class ModbusSlave:
    def __init__(self, register_count=256):
        self.registers = [0] * register_count
        self.log = []

    # --- helpers -------------------------------------------------------
    def _check_range(self, address, count):
        return address >= 0 and (address + count) <= len(self.registers)

    def _exception(self, pdu, code):
        return bytes([pdu[0] | 0x80, code])

    # --- procesamiento -------------------------------------------------
    def handle_pdu(self, pdu):
        function = pdu[0]

        if function == 0x03:  # Read Holding Registers
            if len(pdu) != 5:
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            address, count = struct.unpack(">HH", pdu[1:5])
            if not (1 <= count <= 125):
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            if not self._check_range(address, count):
                return self._exception(pdu, EX_ILLEGAL_ADDRESS)
            data = b"".join(struct.pack(">H", self.registers[address + i]) for i in range(count))
            self.log.append(f"FC03 read {count} reg(s) @ {address}")
            return bytes([function, len(data)]) + data

        if function == 0x06:  # Write Single Register
            if len(pdu) != 5:
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            address, value = struct.unpack(">HH", pdu[1:5])
            if not self._check_range(address, 1):
                return self._exception(pdu, EX_ILLEGAL_ADDRESS)
            self.registers[address] = value
            self.log.append(f"FC06 write @ {address} = 0x{value:04X}")
            return pdu[:5]  # eco de la peticion

        if function == 0x10:  # Write Multiple Registers
            if len(pdu) < 6:
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            address, count, byte_count = struct.unpack(">HHB", pdu[1:6])
            if not (1 <= count <= 123):
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            if byte_count != count * 2:
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            if len(pdu) != 6 + byte_count:
                return self._exception(pdu, EX_ILLEGAL_VALUE)
            if not self._check_range(address, count):
                return self._exception(pdu, EX_ILLEGAL_ADDRESS)
            payload = pdu[6:6 + byte_count]
            values = [struct.unpack(">H", payload[2 * i:2 * i + 2])[0] for i in range(count)]
            for i, value in enumerate(values):
                self.registers[address + i] = value
            self.log.append(f"FC16 write {count} reg(s) @ {address} = " +
                            " ".join(f"0x{v:04X}" for v in values))
            return struct.pack(">BHH", function, address, count)

        return self._exception(pdu, EX_ILLEGAL_FUNCTION)

    # --- red -----------------------------------------------------------
    def serve_forever(self, host="127.0.0.1", port=15020):
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
            server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            server.bind((host, port))
            server.listen(1)
            print(f"Esclavo Modbus TCP escuchando en {host}:{port}", flush=True)

            while True:
                connection, _ = server.accept()
                with connection:
                    self._serve_connection(connection)

    def _serve_connection(self, connection):
        connection.settimeout(5.0)  # un cliente mudo no bloquea al esclavo
        while True:
            header = self._recv_exact(connection, 7)
            if not header:
                return
            transaction_id, protocol_id, length, unit_id = struct.unpack(">HHHB", header)
            # MBAP: el largo del PDU va de 2 a 254 bytes.
            if protocol_id != 0 or length < 2 or length > 254:
                return
            pdu = self._recv_exact(connection, length - 1)
            if not pdu:
                return
            # pdu[0] es el function code; si no hay ninguno, se cierra.


            response_pdu = self.handle_pdu(pdu)
            for entry in self.log:
                print("  " + entry, flush=True)
            self.log.clear()

            response = struct.pack(">HHHB", transaction_id, 0, len(response_pdu) + 1, unit_id) + response_pdu
            connection.sendall(response)

    @staticmethod
    def _recv_exact(connection, count):
        data = b""
        while len(data) < count:
            try:
                chunk = connection.recv(count - len(data))
            except socket.timeout:
                return b""
            if not chunk:
                return b""
            data += chunk
        return data


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 15020
    try:
        ModbusSlave().serve_forever(port=port)
    except KeyboardInterrupt:
        print("\nEsclavo detenido.")
