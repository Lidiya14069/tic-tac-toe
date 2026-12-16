"""Снимки работающей программы для пояснительной записки. Только стандартная библиотека и Pillow."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import subprocess
import time
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'coursework_support' / 'images'
OUT.mkdir(parents=True, exist_ok=True)
u = c.WinDLL('user32')
g = c.WinDLL('gdi32')
for name, args, restype in [
    ('FindWindowW', [w.LPCWSTR, w.LPCWSTR], w.HWND),
    ('GetDlgItem', [w.HWND, c.c_int], w.HWND),
    ('GetWindowThreadProcessId', [w.HWND, c.POINTER(w.DWORD)], w.DWORD),
    ('GetWindowTextW', [w.HWND, w.LPWSTR, c.c_int], c.c_int),
    ('SendMessageTimeoutW', [w.HWND, w.UINT, w.WPARAM, w.LPARAM, w.UINT, w.UINT, c.POINTER(c.c_size_t)], c.c_ssize_t),
    ('GetWindowRect', [w.HWND, c.POINTER(w.RECT)], w.BOOL),
    ('GetWindowDC', [w.HWND], w.HDC),
    ('ReleaseDC', [w.HWND, w.HDC], c.c_int),
    ('PrintWindow', [w.HWND, w.HDC, w.UINT], w.BOOL),
    ('UpdateWindow', [w.HWND], w.BOOL),
    ('PostMessageW', [w.HWND, w.UINT, w.WPARAM, w.LPARAM], w.BOOL),
]:
    fn = getattr(u, name)
    fn.argtypes, fn.restype = args, restype
for name, args, restype in [
    ('CreateCompatibleDC', [w.HDC], w.HDC),
    ('CreateCompatibleBitmap', [w.HDC, c.c_int, c.c_int], w.HBITMAP),
    ('SelectObject', [w.HDC, w.HANDLE], w.HANDLE),
    ('GetDIBits', [w.HDC, w.HBITMAP, w.UINT, w.UINT, c.c_void_p, c.c_void_p, w.UINT], c.c_int),
    ('DeleteObject', [w.HANDLE], w.BOOL),
    ('DeleteDC', [w.HDC], w.BOOL),
]:
    fn = getattr(g, name)
    fn.argtypes, fn.restype = args, restype

def msg(hwnd, message, wp=0, lp=0):
    result = c.c_size_t()
    assert u.SendMessageTimeoutW(hwnd, message, wp, lp, 2, 4000, c.byref(result)), hex(message)
    return result.value

def child(hwnd, identifier):
    result = u.GetDlgItem(hwnd, identifier)
    assert result, identifier
    return result

def select(hwnd, identifier, index):
    msg(child(hwnd, identifier), 0x14E, index)
    msg(hwnd, 0x111, identifier | (1 << 16), child(hwnd, identifier))

def click(hwnd, identifier):
    msg(child(hwnd, identifier), 0xF5)

def text(hwnd):
    buffer = c.create_unicode_buffer(512)
    msg(hwnd, 0xD, 512, c.addressof(buffer))
    return buffer.value

def snapshot(hwnd, filename):
    u.UpdateWindow(hwnd)
    rect = w.RECT()
    assert u.GetWindowRect(hwnd, c.byref(rect))
    width, height = rect.right - rect.left, rect.bottom - rect.top
    dc = u.GetWindowDC(hwnd)
    memory = g.CreateCompatibleDC(dc)
    bitmap = g.CreateCompatibleBitmap(dc, width, height)
    previous = g.SelectObject(memory, bitmap)
    try:
        assert u.PrintWindow(hwnd, memory, 2)
        g.SelectObject(memory, previous)
        header = c.create_string_buffer(40)
        import struct
        struct.pack_into('<IiiHHIIiiII', header, 0, 40, width, -height, 1, 32, 0, width * height * 4, 0, 0, 0, 0)
        pixels = c.create_string_buffer(width * height * 4)
        assert g.GetDIBits(memory, bitmap, 0, height, pixels, header, 0)
        Image.frombytes('RGB', (width, height), pixels.raw, 'raw', 'BGRX').save(OUT / filename)
    finally:
        g.DeleteObject(bitmap)
        g.DeleteDC(memory)
        u.ReleaseDC(hwnd, dc)

def wait_window(class_name, identifier, pid):
    for _ in range(100):
        handle = u.FindWindowW(class_name, None)
        owner_pid = w.DWORD()
        if handle:
            u.GetWindowThreadProcessId(handle, c.byref(owner_pid))
        if handle and owner_pid.value == pid and u.GetDlgItem(handle, identifier):
            msg(handle, 0)
            return handle
        time.sleep(0.05)
    raise RuntimeError('Не найдено окно запущенной копии игры')

def draw_classes():
    im = Image.new('RGB', (1500, 860), 'white')
    draw = ImageDraw.Draw(im)
    font = ImageFont.truetype('C:/Windows/Fonts/times.ttf', 29)
    bold = ImageFont.truetype('C:/Windows/Fonts/timesbd.ttf', 32)
    def box(rect, name, lines):
        draw.rectangle(rect, outline='black', width=3)
        x, y, right, bottom = rect
        draw.text(((x + right) / 2, y + 25), name, font=bold, anchor='mm', fill='black')
        draw.line((x, y + 52, right, y + 52), fill='black', width=2)
        for i, line in enumerate(lines):
            draw.text((x + 16, y + 68 + i * 36), line, font=font, fill='black')
    box((470, 35, 1010, 220), 'Game', ['board: Board; computer: Computer', 'tournamentWindow: TournamentWindow', 'run(), playMove(), newGame()'])
    box((35, 340, 475, 540), 'Board', ['cells: array<char, 9>', 'makeMove(), hasWinner()', 'winningLine(), freeCells()'])
    box((535, 340, 965, 540), 'Computer', ['generator: mt19937', 'chooseMove(), bestMove()', 'score(), winningMove()'])
    box((1025, 340, 1465, 540), 'TournamentWindow', ['tournament: Tournament', 'show(), paint(), refresh()', 'recordWinner()'])
    box((1025, 650, 1465, 835), 'Tournament', ['rounds, players, wins, places', 'start(), recordWinner()', 'matchTitle(), standings()'])
    for x in (255, 750, 1245):
        draw.line((740, 220, 740, 280, x, 280, x, 338), fill='black', width=3)
        draw.polygon(((x, 338), (x - 8, 320), (x + 8, 320)), fill='black')
    draw.line((1245, 540, 1245, 648), fill='black', width=3)
    draw.polygon(((1245, 648), (1237, 630), (1253, 630)), fill='black')
    draw.text((35, 620), 'Стрелка: содержит объект указанного класса', font=font, fill='black')
    draw.text((35, 665), 'Match и Standing — структуры данных турнира', font=font, fill='black')
    im.save(OUT / 'classes.png')

if __name__ == '__main__':
    process = subprocess.Popen([str(ROOT / 'tic_tac_toe.exe')], cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        main = wait_window('SimpleTicTacToe', 3, process.pid)
        for position in (1, 4, 2, 5, 3): click(main, 99 + position)
        snapshot(main, 'main.png')
        select(main, 1, 2)
        bracket = wait_window('TicTacToeTournament', 11, process.pid)
        select(bracket, 10, 2)
        names = ['Анна', 'Борис', 'Виктория', 'Глеб', 'Дарья', 'Егор', 'Жанна', 'Зоя']
        for i, name in enumerate(names):
            value = c.create_unicode_buffer(name)
            msg(child(bracket, 1000 + i), 0xC, 0, c.addressof(value))
        click(bracket, 11)
        for match in range(12):
            for position in (1, 4, 2, 5, 3): click(main, 99 + position)
            if match + 1 < 12: click(main, 3)
        assert 'Чемпион: Анна' in text(child(bracket, 20))
        snapshot(bracket, 'knockout.png')
        draw_classes()
        print('Снимки игры, турнира на выбывание и схема классов готовы.')
    finally:
        if 'main' in locals(): u.PostMessageW(main, 0x10, 0, 0)
        try: process.wait(timeout=5)
        except subprocess.TimeoutExpired: process.terminate(); process.wait(timeout=5)
