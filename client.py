import asyncio
import websockets
import numpy as np
import matplotlib
matplotlib.use('TkAgg')
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
import threading

# ================= НАСТРОЙКИ =================
URI = "ws://localhost:1037/stream"

MAX_SIN_POINTS = 500
MAX_FFT_POINTS = 2048

PACKET_SIN = 0
PACKET_FFT = 1
# ============================================

SIN_BUFFER = []
FFT_BUFFER = []

BUF_LOCK = threading.Lock()
ani = None


def _bytes_to_int_le(b: bytes, signed=False) -> int:
    return int.from_bytes(b, "little", signed=signed)


def _safe_frombuffer(payload: bytes, dtype):
    item = np.dtype(dtype).itemsize
    if len(payload) < item:
        return np.array([], dtype=dtype)
    cut = (len(payload) // item) * item
    return np.frombuffer(payload[:cut], dtype=dtype)


# ================= ГРАФИК =================
def update_plot(frame):
    with BUF_LOCK:
        sin = np.array(SIN_BUFFER[-MAX_SIN_POINTS:], dtype=np.int16) if SIN_BUFFER else None
        fft = np.array(FFT_BUFFER[:MAX_FFT_POINTS], dtype=np.float32) if FFT_BUFFER else None


    ax1.cla()
    ax2.cla()

    # --- SIN ---
    if sin is not None and sin.size:
        ax1.plot(sin, linewidth=1.5)
        ax1.set_ylim(-32768, 32767)
    ax1.set_title("Live SIN")
    ax1.set_ylabel("Amplitude")
    ax1.grid(True, alpha=0.3)

    # --- FFT (dB, нормализованный) ---
    if fft is not None and fft.size:
        ax2.plot(fft, linewidth=1.5)
        ax2.set_ylim(-120, 5)
    ax2.set_title("Live FFT (dB, peak = 0 dB)")
    ax2.set_xlabel("Bins")
    ax2.set_ylabel("dB")
    ax2.grid(True, alpha=0.3)

    plt.tight_layout()


# ================= WEBSOCKET =================
async def receive_data():
    state = "META_SIZE"
    meta_size = 0
    meta = b""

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
                    meta_size = _bytes_to_int_le(msg[:2])
                    meta = b""
                    state = "META" if meta_size else "DATA_SIZE"

                elif state == "META":
                    if len(msg) < meta_size:
                        continue
                    meta = msg[:meta_size]
                    state = "DATA_SIZE"

                elif state == "DATA_SIZE":
                    # data_size не используем
                    state = "DATA"

                elif state == "DATA":
                    payload = msg

                    pkt_type = None
                    if len(meta) >= 4:
                        pkt_type = _bytes_to_int_le(meta[:4], signed=True)

                    # ---------- SIN ----------
                    if pkt_type == PACKET_SIN:
                        arr = _safe_frombuffer(payload, np.int16)
                        if arr.size:
                            with BUF_LOCK:
                                SIN_BUFFER.extend(arr.tolist())

                    # ---------- FFT ----------
                    elif pkt_type == PACKET_FFT:
                        mag = _safe_frombuffer(payload, np.float32)
                        if mag.size:
                            # убрать DC
                            if mag.size > 1:
                                mag = mag[1:]

                            # dB
                            eps = 1e-12
                            db = 20.0 * np.log10(mag + eps)

                            # нормализация к пику
                            db -= float(np.max(db))

                            # пол
                            db = np.maximum(db, -120.0)

                            with BUF_LOCK:
                                FFT_BUFFER.clear()
                                FFT_BUFFER.extend(db.tolist())

                    state = "META_SIZE"

            except websockets.ConnectionClosed:
                print("Соединение закрыто")
                break
            except Exception as e:
                print("Ошибка:", e)


def start_websocket():
    loop = asyncio.new_event_loop()
    asyncio.set_event_loop(loop)
    loop.run_until_complete(receive_data())


# ================= ЗАПУСК =================
def start_plot():
    global ani, fig, ax1, ax2
    fig = plt.figure(figsize=(10, 8))
    ax1 = fig.add_subplot(2, 1, 1)
    ax2 = fig.add_subplot(2, 1, 2)
    ani = FuncAnimation(fig, update_plot, interval=50, cache_frame_data=False)
    plt.show()


if __name__ == "__main__":
    print("Запуск клиента...")
    print("Сервер должен быть запущен")
    print("Пример:")
    print('curl -X POST http://localhost:1037/signal '
          '-d \'{"amplitude":10000,"frequency":440,"sample_rate_hz":44100,"fft_rate":8192,"fft_enable":true}\'')

    ws_thread = threading.Thread(target=start_websocket, daemon=True)
    ws_thread.start()

    start_plot()
