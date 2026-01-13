# client.py — SIN + FFT(dB), правильный приём пакета ConnectionPtrWrapper

import asyncio
import websockets
import numpy as np
import matplotlib
matplotlib.use('TkAgg')
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
import threading

URI = "ws://localhost:1037/stream"

SIN_BUFFER = []
FFT_BUFFER = []

MAX_SIN_POINTS = 500
MAX_FFT_POINTS = 2048  # сколько точек FFT(dB) отображать

ani = None
BUF_LOCK = threading.Lock()

# PacketType (enum class PacketType : int { Sin, FFT })
PACKET_SIN = 0
PACKET_FFT = 1


def _bytes_to_int_le(b: bytes, signed=False) -> int:
    return int.from_bytes(b, "little", signed=signed)


def _safe_frombuffer(payload: bytes, dtype: np.dtype):
    item = np.dtype(dtype).itemsize
    if len(payload) < item:
        return np.array([], dtype=dtype)
    cut = (len(payload) // item) * item
    if cut != len(payload):
        payload = payload[:cut]
    return np.frombuffer(payload, dtype=dtype)


def update_plot(frame):
    with BUF_LOCK:
        sin = np.array(SIN_BUFFER[-MAX_SIN_POINTS:], dtype=np.int16) if SIN_BUFFER else None
        fft = np.array(FFT_BUFFER[-MAX_FFT_POINTS:], dtype=np.float32) if FFT_BUFFER else None

    ax1.cla()
    ax2.cla()

    # SIN
    if sin is not None and sin.size > 0:
        x = np.arange(sin.size)
        ax1.plot(x, sin, linewidth=1.5)
        ax1.set_ylim(-32768, 32767)
    ax1.set_title("Live SIN from C++ Server")
    ax1.set_xlabel("Samples")
    ax1.set_ylabel("Amplitude (int16)")
    ax1.grid(True, alpha=0.3)

    # FFT (dB)
    if fft is not None and fft.size > 0:
        x2 = np.arange(fft.size)
        ax2.plot(x2, fft, linewidth=1.5)
    ax2.set_title("Live FFT (dB) from C++ Server")
    ax2.set_xlabel("Bins")
    ax2.set_ylabel("dB (20*log10)")
    ax2.grid(True, alpha=0.3)

    plt.tight_layout()


async def receive_data():
    # state machine по сообщениям WS: meta_size -> meta -> data_size -> data
    state = "META_SIZE"
    meta_size = 0
    meta = b""
    data_size_declared = 0

    try:
        async with websockets.connect(URI) as ws:
            print(f"Подключено к {URI}")

            while True:
                try:
                    msg = await ws.recv()
                    if not isinstance(msg, (bytes, bytearray)):
                        continue
                    msg = bytes(msg)

                    if state == "META_SIZE":
                        if len(msg) < 2:
                            continue
                        meta_size = _bytes_to_int_le(msg[:2], signed=False)
                        meta = b""
                        state = "META" if meta_size > 0 else "DATA_SIZE"

                    elif state == "META":
                        if len(msg) < meta_size:
                            # в твоём сервере обычно приходит одним куском, но если вдруг меньше — ждём дальше
                            # (упрощённо: пропускаем такие редкости)
                            continue
                        meta = msg[:meta_size]
                        state = "DATA_SIZE"

                    elif state == "DATA_SIZE":
                        if len(msg) < 2:
                            continue
                        data_size_declared = _bytes_to_int_le(msg[:2], signed=False)
                        state = "DATA"

                    elif state == "DATA":
                        payload = msg  # берём фактическую длину сообщения

                        pkt_type = None
                        if len(meta) >= 4:
                            pkt_type = _bytes_to_int_le(meta[:4], signed=True)

                        if pkt_type == PACKET_SIN:
                            arr = _safe_frombuffer(payload, np.int16)
                            if arr.size:
                                with BUF_LOCK:
                                    SIN_BUFFER.extend(arr.tolist())

                        elif pkt_type == PACKET_FFT:
                            arr = _safe_frombuffer(payload, np.float32)
                            if arr.size:
                                # Если это Re/Im (complex), считаем модуль.
                                # Иначе считаем, что это уже амплитуда/модуль.
                                if arr.size % 2 == 0 and arr.size >= 8:
                                    re = arr[0::2]
                                    im = arr[1::2]
                                    mag = np.sqrt(re * re + im * im)
                                else:
                                    mag = arr

                                # Берём половину спектра (для real-сигнала)
                                if mag.size >= 2:
                                    mag = mag[: mag.size // 2]

                                # Убираем DC (нулевой бин), чтобы не доминировал
                                if mag.size > 1:
                                    mag = mag[1:]

                                # Перевод в dB
                                eps = 1e-12
                                mag_db = 20.0 * np.log10(mag + eps)

                                with BUF_LOCK:
                                    FFT_BUFFER.clear()
                                    FFT_BUFFER.extend(mag_db.tolist())

                        # print(f"pkt={pkt_type} declared={data_size_declared} actual={len(payload)}")
                        state = "META_SIZE"

                except websockets.ConnectionClosed:
                    print("Соединение закрыто")
                    break

    except Exception as e:
        print(f"Ошибка подключения: {e}")


def start_websocket():
    loop = asyncio.new_event_loop()
    asyncio.set_event_loop(loop)
    loop.run_until_complete(receive_data())


def start_plot():
    global ani, fig, ax1, ax2
    fig = plt.figure(figsize=(10, 8))
    ax1 = fig.add_subplot(2, 1, 1)
    ax2 = fig.add_subplot(2, 1, 2)

    ani = FuncAnimation(fig, update_plot, interval=50, cache_frame_data=False)
    plt.show()


if __name__ == "__main__":
    print("Запуск клиента...")
    print("1. Убедись, что C++ сервер запущен: ./build/signal")
    print("2. Включи сигнал: curl -X POST http://localhost:1037/signal -d '{\"amplitude\":10000,\"frequency\":50}'")

    ws_thread = threading.Thread(target=start_websocket, daemon=True)
    ws_thread.start()

    start_plot()
