"""Moves after a win are rejected by Board and by the solver."""

import pytest

from bitbully import BitBully, Board

WON = "0101010"  # Yellow wins vertically in column 0


def test_play_after_win_is_rejected() -> None:
    """Board.play rejects single moves, lists and strings after a win; the board is unchanged."""
    board = Board(WON)
    assert board.has_win()
    before = board.copy()
    for col in range(7):
        assert board.is_legal_move(col)  # only checks the column
        assert not board.play(col)
        assert not board.play([col])
        assert not board.play(str(col))
    assert board == before
    assert board.legal_moves() == []
    assert board.legal_moves(non_losing=True, order_moves=True) == []


@pytest.mark.parametrize("init", ["01010101", [0, 1, 0, 1, 0, 1, 0, 1]])
def test_board_from_moves_past_a_win_is_invalid(init: str | list[int]) -> None:
    """A move sequence that continues after a win can't build a board."""
    with pytest.raises(ValueError, match="Invalid initial board state"):
        Board(init)


def test_play_on_copy_raises_for_illegal_moves() -> None:
    """play_on_copy raises for a full or invalid column and after a win."""
    with pytest.raises(ValueError, match="Illegal move"):
        Board("333333").play_on_copy(3)  # full column
    with pytest.raises(ValueError, match="Illegal move"):
        Board().play_on_copy(7)  # out of range
    with pytest.raises(ValueError, match="Illegal move"):
        Board(WON).play_on_copy(1)  # game already won
    board = Board("33")
    new_board = board.play_on_copy(4)
    assert new_board.count_tokens() == 3
    assert board.count_tokens() == 2


def test_solver_on_finished_game() -> None:
    """The solver reports a won position instead of scoring moves that can't occur."""
    agent = BitBully(opening_book=None)
    board = Board(WON)
    assert agent.score_all_moves(board) == {}
    with pytest.raises(ValueError, match="already won"):
        agent.score_move(board, 1)
    with pytest.raises(ValueError, match="No legal moves available"):
        agent.best_move(board)
