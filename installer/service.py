"""USB service-mode transport for the Panasonic DC-G100D (MC3231).

This module contains transport only.  It knows how to exchange the small
vendor frames used by the G100D engineering interface; it does not decide
which addresses are safe to modify.  All policy lives in ram_image.py and
g100d_installer.py.

Windows: bind interface 04da:2370 to WinUSB with Zadig, not 04da:2372.
The camera side of this interface is documented by community research and is
not a Panasonic-supported installation API.
"""
from __future__ import annotations

import struct
import time

VID = 0x04DA
PID = 0x2370
CLASS_LEN = {0x08: 16, 0x01: 1030, 0x02: 32774, 0x03: 8198, 0x04: 4102, 0x05: 106, 0x10: 262}


class ServiceError(RuntimeError):
    """The camera did not answer a service-mode request."""


class Service:
    """One open handle to 04da:2370.

    A service session has a small and variable command budget.  Callers create
    a fresh instance after the camera has been power-cycled.
    """

    def __init__(self, pid: int | None = None, *, timeout_ms: int = 3000):
        import usb.core
        import usb.util

        self.core, self.util = usb.core, usb.util
        self.timeout_ms = timeout_ms
        try:
            import libusb_package
            backend = libusb_package.get_libusb1_backend()
        except Exception:
            backend = None
        self.dev = (
            self.core.find(idVendor=VID, idProduct=pid, backend=backend)
            if pid is not None
            else self.core.find(idVendor=VID, idProduct=PID, backend=backend)
        )
        if self.dev is None:
            wanted = pid if pid is not None else PID
            raise ServiceError(
                f"未找到 04DA:{wanted:04X}。请确认相机已进入工程服务模式、"
                "USB 线已连接且 04DA:2370 已绑定 WinUSB。"
            )
        try:
            self.dev.set_configuration()
        except Exception:
            pass
        cfg = self.dev.get_active_configuration()
        self.ep_out = self.ep_in = None
        for intf in cfg:
            for ep in intf:
                direction = self.util.endpoint_direction(ep.bEndpointAddress)
                kind = self.util.endpoint_type(ep.bmAttributes)
                if kind == self.util.ENDPOINT_TYPE_BULK and direction == self.util.ENDPOINT_OUT and self.ep_out is None:
                    self.ep_out = ep
                if kind == self.util.ENDPOINT_TYPE_BULK and direction == self.util.ENDPOINT_IN and self.ep_in is None:
                    self.ep_in = ep
            if self.ep_out is not None and self.ep_in is not None:
                break
        if self.ep_out is None or self.ep_in is None:
            self.close()
            raise ServiceError("04DA:2370 存在，但没有找到工程接口的批量端点。")

    def close(self) -> None:
        if getattr(self, "dev", None) is not None:
            try:
                self.util.dispose_resources(self.dev)
            except Exception:
                pass
            self.dev = None

    def __enter__(self):
        return self

    def __exit__(self, *_exc):
        self.close()

    def _setup(self, index: int) -> None:
        self.dev.ctrl_transfer(0x40, 0x00, 0x0000, index, None, timeout=self.timeout_ms)

    @staticmethod
    def _frame(cls: int, op: int, operands: bytes = b"") -> bytes:
        length = CLASS_LEN[cls]
        frame = bytearray(length)
        frame[0] = cls
        frame[1] = 0x00
        frame[2] = 0xFF
        frame[3] = op
        frame[4:4 + len(operands)] = operands
        frame[length - 2] = sum(frame[1:length - 2]) & 0xFF
        return bytes(frame)

    def _read_n(self, n: int, timeout: int, retries: int = 4) -> bytes:
        buf = bytearray()
        empties = 0
        deadline = time.time() + 6.0 + n / 20000.0
        while len(buf) < n and time.time() < deadline:
            try:
                chunk = self.ep_in.read(n - len(buf), timeout).tobytes()
            except Exception:
                chunk = b""
            if chunk:
                buf += chunk
                empties = 0
            else:
                empties += 1
                if empties >= retries:
                    break
        return bytes(buf)

    def cmd(self, cls: int, op: int, operands: bytes = b""):
        self._setup(0)
        self.ep_out.write(self._frame(cls, op, operands), timeout=5000)
        first = b""
        deadline = time.time() + 6.0
        while not first and time.time() < deadline:
            self._setup(1)
            first = self._read_n(1, 800, 1)
        if not first:
            raise ServiceError(f"设备没有回应操作 {op:#04x}；本次服务通道可能已结束。")
        rcls = first[0]
        self._setup(1)
        payload = self._read_n(CLASS_LEN.get(rcls, 16), self.timeout_ms)
        if not payload:
            raise ServiceError("读取服务模式应答时连接中断。")
        return rcls, payload

    def read_block(self, addr: int) -> bytes:
        """Read exactly 1 KiB using opcode 0x5C."""
        _rcls, reply = self.cmd(0x01, 0x5C, struct.pack("<II", addr, addr + 1024))
        if len(reply) < 1028:
            raise ServiceError(f"0x5C 应答过短：{len(reply)} 字节，预期至少 1028。")
        return reply[4:1028]

    def read16(self, addr: int) -> bytes:
        """Read one little-endian halfword using opcode 0x9B."""
        _rcls, reply = self.cmd(0x08, 0x9B, struct.pack("<I", addr))
        if len(reply) < 6:
            raise ServiceError(f"0x9B 应答过短：{len(reply)} 字节。")
        return reply[4:6]

    def write16(self, addr: int, value: int) -> None:
        """Write one little-endian halfword using opcode 0x9C."""
        self.cmd(0x08, 0x9C, struct.pack("<I", addr) + struct.pack("<H", value & 0xFFFF))
