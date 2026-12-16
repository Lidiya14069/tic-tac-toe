"""Проверка оконной игры после добавления матчей за все места."""
import importlib.util
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location('capture', root / 'coursework_support/capture_project.py')
capture = importlib.util.module_from_spec(spec)
spec.loader.exec_module(capture)

process = subprocess.Popen([str(root / 'tic_tac_toe.exe')], cwd=root,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
try:
    main = capture.wait_window('SimpleTicTacToe', 3, process.pid)
    capture.select(main, 1, 2)
    bracket = capture.wait_window('TicTacToeTournament', 11, process.pid)
    capture.select(bracket, 10, 2)
    names = ['Анна', 'Борис', 'Виктория', 'Глеб', 'Дарья', 'Егор', 'Жанна', 'Зоя']
    for i, name in enumerate(names):
        value = capture.c.create_unicode_buffer(name)
        capture.msg(capture.child(bracket, 1000 + i), 0xC, 0, capture.c.addressof(value))
    capture.click(bracket, 11)
    for match in range(12):
        if match == 9:
            initial = capture.text(capture.child(bracket, 20))
            assert '3–4' in initial
            for position in (1, 2, 3, 5, 4, 6, 8, 7, 9): capture.click(main, 99 + position)
            assert capture.text(capture.child(bracket, 20)) == initial
            assert capture.text(capture.child(main, 3)) == 'Переиграть матч'
            capture.click(main, 3)
        for position in (1, 4, 2, 5, 3): capture.click(main, 99 + position)
        summary = capture.text(capture.child(bracket, 20))
        if match < 11:
            assert 'Чемпион:' not in summary
            assert capture.text(capture.child(main, 3)) == 'Следующий матч'
            capture.click(main, 3)
        else:
            assert 'Чемпион: Анна' in summary
            assert capture.text(capture.child(main, 3)) == 'Новый турнир'
    capture.snapshot(bracket, 'knockout_places.png')
    print('8 players: all 12 games, bronze replay and completion after 7-8 match OK')
    capture.select(bracket, 10, 1)
    capture.click(bracket, 11)
    for match in range(4):
        for position in (1, 4, 2, 5, 3): capture.click(main, 99 + position)
        if match < 3: capture.click(main, 3)
    assert 'Чемпион: Анна' in capture.text(capture.child(bracket, 20))
    print('4 players: final and bronze match OK')
    assert not capture.u.GetDlgItem(bracket, 12)
    capture.select(bracket, 10, 0)
    capture.click(bracket, 11)
    for position in (1, 4, 2, 5, 3): capture.click(main, 99 + position)
    assert 'Чемпион: Анна' in capture.text(capture.child(bracket, 20))
    print('2 players OK; tournament format selector removed')
finally:
    if 'main' in locals(): capture.u.PostMessageW(main, 0x10, 0, 0)
    try: process.wait(timeout=5)
    except subprocess.TimeoutExpired: process.terminate(); process.wait(timeout=5)
