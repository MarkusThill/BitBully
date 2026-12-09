"""Tests for rejecting impossible positions and for seeded random boards."""

import pytest

import bitbully.bitbully_core as bbc
from bitbully import Board


def grid(*columns: list[int]) -> list[list[int]]:
    """Build a column-major 7x6 grid from bottom-up column contents.

    Args:
        *columns (list[int]): The stones of each column, from the bottom up.

    Returns:
        list[list[int]]: The grid, with empty cells filled in.
    """
    cols = [list(col) + [0] * (6 - len(col)) for col in columns]
    return cols + [[0] * 6 for _ in range(7 - len(cols))]


# ── isValid: positions with four in a row ───────────────────────────


@pytest.mark.parametrize(
    ("name", "board"),
    [
        ("yellow wins vertically with the last move", grid([1, 1, 1, 1], [2, 2, 2])),
        ("red wins vertically with the last move", grid([1, 1, 1], [2, 2, 2, 2], [1])),
        # Yellow played column 1 first and won in column 0 afterwards.
        ("winner has another top stone", grid([1, 1, 1, 1], [2, 2, 2, 1], [2])),
    ],
)
def test_valid_winning_positions(name: str, board: list[list[int]]) -> None:
    """Positions that end with the winning move are valid."""
    assert bbc.BoardCore.isValid(board), name


@pytest.mark.parametrize(
    ("name", "board"),
    [
        ("both players have four in a row", grid([1, 1, 1, 1], [2, 2, 2, 2])),
        ("yellow has four, but red moved last", grid([1, 1, 1, 1], [2, 2, 2], [2])),
        ("red has four, but yellow moved last", grid([1, 1, 1], [2, 2, 2, 2], [1], [1])),
        ("yellow kept playing: five in a column", grid([1, 1, 1, 1, 1], [2, 2, 2, 2])),
        # The four in row 0 is covered by other stones, so it was not the last move.
        ("win covered by later moves", grid([1, 2, 2], [1, 2], [1, 1, 2], [1, 2, 1], [2, 1])),
    ],
)
def test_invalid_winning_positions(name: str, board: list[list[int]]) -> None:
    """Positions where play continued after a win are invalid."""
    assert not bbc.BoardCore.isValid(board), name
    assert not bbc.BoardCore().setBoard(board), name
    with pytest.raises(ValueError, match="Invalid initial board state"):
        Board(board)


def test_last_move_completes_two_lines() -> None:
    """One stone can complete two lines at once (here horizontal and diagonal)."""
    board = Board("52643253563530644")
    assert board.has_win()
    assert bbc.BoardCore.isValid(board.to_array())
    assert Board(board.to_array()) == board


def test_positions_from_legal_play_are_valid() -> None:
    """Every position reached by legal moves, up to and including a win, is valid."""
    for seed in range(300):
        moves = Board.random_board(seed % 41, forbid_direct_win=False, seed=seed)[1]
        for column in range(7):
            board = Board(moves)
            if board.is_legal_move(column):
                board.play(column)
                assert bbc.BoardCore.isValid(board.to_array()), [*moves, column]


# ── random boards with a seed ───────────────────────────────────────


def test_same_seed_gives_same_board() -> None:
    """The same seed gives the same moves and board."""
    b1, moves1 = Board.random_board(20, forbid_direct_win=True, seed=123)
    b2, moves2 = Board.random_board(20, forbid_direct_win=True, seed=123)
    assert moves1 == moves2
    assert b1 == b2


def test_seed_is_platform_independent() -> None:
    """A seed gives the same moves on every platform and compiler."""
    _, moves = Board.random_board(20, forbid_direct_win=True, seed=123)
    assert moves == [6, 0, 6, 0, 5, 0, 2, 2, 2, 1, 0, 1, 4, 6, 2, 1, 6, 3, 5, 4]


def test_different_seeds_give_different_boards() -> None:
    """Different seeds give different move sequences."""
    sequences = {tuple(Board.random_board(12, forbid_direct_win=True, seed=s)[1]) for s in range(20)}
    assert len(sequences) > 1


def test_without_seed_boards_differ() -> None:
    """Without a seed, repeated calls give different boards."""
    sequences = {tuple(Board.random_board(12, forbid_direct_win=True)[1]) for _ in range(20)}
    assert len(sequences) > 1


def test_core_random_board_accepts_seed() -> None:
    """The binding accepts the seed positionally and by name, and None means no seed."""
    _, a = bbc.BoardCore.randomBoard(10, True, 5)
    _, b = bbc.BoardCore.randomBoard(10, True, seed=5)
    assert a == b
    _, c = bbc.BoardCore.randomBoard(10, True, None)
    assert len(c) == 10


@pytest.mark.parametrize("seed", [0, 2**64 - 1])
def test_seed_range_limits(seed: int) -> None:
    """The smallest and largest seeds are accepted."""
    _, moves = Board.random_board(8, forbid_direct_win=True, seed=seed)
    assert len(moves) == 8


@pytest.mark.parametrize("seed", [-1, 2**64])
def test_seed_out_of_range(seed: int) -> None:
    """Seeds outside [0, 2**64) raise ValueError."""
    with pytest.raises(ValueError, match="seed must be between"):
        Board.random_board(8, forbid_direct_win=True, seed=seed)
