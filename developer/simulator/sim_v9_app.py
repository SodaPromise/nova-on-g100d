#!/usr/bin/env python3
"""
sim_v9_app.py - Interactive 960x640 PC Simulator for G100D-NOVA
Uses exact same 720x24 -> 960x32 4:3 band scaler + original NOVA UI core + Simplified Chinese i18n.
Also supports --smoke to capture verification screenshots headlessly.
"""
import ctypes
from preview_version import VERSION
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
DLL_PATH = os.path.join(OUT, "g100d_v9_sim.dll")
LUT_PACK = os.environ.get("NOVA_LUT_PACK", "")
if LUT_PACK and not os.path.isfile(LUT_PACK):
    raise FileNotFoundError(LUT_PACK)

W, H = 960, 640

def load_dll():
    dll = ctypes.CDLL(DLL_PATH)
    dll.v9_init.argtypes = [ctypes.c_char_p]
    dll.v9_init.restype = ctypes.c_int
    dll.v9_open.argtypes = []
    dll.v9_is_open.restype = ctypes.c_int
    dll.v9_set_lang.argtypes = [ctypes.c_int]
    dll.v9_key.argtypes = [ctypes.c_int]
    dll.v9_touch.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int]
    dll.v9_render.argtypes = [ctypes.c_uint32, ctypes.c_void_p]
    return dll

def render_img(dll, buf, dt=28):
    dll.v9_render(dt, buf)
    return Image.frombuffer("RGBA", (W, H), buf, "raw", "RGBA", 0, 1).convert("RGB")

def run_smoke():
    dll = load_dll()
    dll.v9_init(LUT_PACK.encode("utf-8"))
    buf = (ctypes.c_uint8 * (W * H * 4))()
    for _ in range(15):
        dll.v9_render(28, buf)
    render_img(dll, buf).save(os.path.join(OUT, "v9_home_zh.png"))

    # Enter Film Shelf (tap or press MENU/SET on Film card)
    dll.v9_key(5)  # SET -> open Film Shelf
    for _ in range(25):
        dll.v9_render(28, buf)
    render_img(dll, buf).save(os.path.join(OUT, "v9_shelf_zh.png"))

    # Right swipe to animate spring carousel
    dll.v9_key(4)
    for _ in range(15):
        dll.v9_render(28, buf)
    render_img(dll, buf).save(os.path.join(OUT, "v9_shelf_scroll_zh.png"))

    # Switch to English to verify instant bilingual switch
    dll.v9_set_lang(1)
    for _ in range(5):
        dll.v9_render(28, buf)
    render_img(dll, buf).save(os.path.join(OUT, "v9_shelf_en.png"))
    print("Smoke screenshots saved to", OUT)

def run_gui():
    import tkinter as tk
    from PIL import ImageTk

    dll = load_dll()
    dll.v9_init(LUT_PACK.encode("utf-8"))
    buf = (ctypes.c_uint8 * (W * H * 4))()

    root = tk.Tk()
    root.title(f"G100D-NOVA {VERSION} (960x640 原版 NOVA 核心 + 4:3 缩放 + 汉化 | L键切换中英)")
    root.resizable(False, False)
    lbl = tk.Label(root, bg="black")
    lbl.pack()

    lang_state = [0]

    def on_key(e):
        km = {"Up": 1, "Down": 2, "Left": 3, "Right": 4, "Return": 5, "space": 6, "Escape": 7, "BackSpace": 7, "p": 8, "P": 8}
        if e.keysym in ("l", "L"):
            lang_state[0] ^= 1
            dll.v9_set_lang(lang_state[0])
            return
        if e.keysym in km:
            dll.v9_key(km[e.keysym])

    lbl.bind("<ButtonPress-1>", lambda e: dll.v9_touch(e.x, e.y, 1))
    lbl.bind("<B1-Motion>",     lambda e: dll.v9_touch(e.x, e.y, 3))
    lbl.bind("<ButtonRelease-1>", lambda e: dll.v9_touch(e.x, e.y, 2))
    root.bind("<Key>", on_key)

    photo_ref = [None]
    def tick():
        img = render_img(dll, buf, 28)
        photo = ImageTk.PhotoImage(img)
        lbl.configure(image=photo)
        photo_ref[0] = photo
        root.after(28, tick)

    tick()
    root.mainloop()

if __name__ == "__main__":
    if "--smoke" in sys.argv:
        run_smoke()
    else:
        run_gui()
