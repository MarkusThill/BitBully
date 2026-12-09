"""Solver scores checked against values from an independent solver.

The expected scores were computed once with Pascal Pons' solver
(``thirdParty/connect4``, ``Solver::analyze``), which uses the same score
convention as BitBully. ``None`` marks a full column. The C++ tests in
``gtests/BitBullyTest.cpp`` compare against Pons' solver directly.
"""

import pytest

from bitbully import BitBully, Board

# Move sequence -> score of each column (0-6), from Pons' solver.
EXPECTED: dict[str, list[int | None]] = {
    # 13 stones: one drawing move, every other move loses.
    "2245206420512": [-14, -14, -2, -14, -14, -14, -14],
    # 14 stones: winning, drawing and losing moves.
    "00065653521514": [-2, 2, 0, 2, -2, 0, 2],
    # 16 stones: every legal move loses; column 0 is full.
    "3501403504035006": [None, -9, -11, -2, -2, -4, -4],
    # 20 stones: column 2 wins at once, (42 + 1 - 20) // 2 = 11.
    "22452064205123060353": [-11, -11, 11, -11, -11, -11, -11],
    # 21 stones: every move loses.
    "264123362663021440524": [-10, -10, -10, -4, -10, -10, -10],
}


@pytest.fixture(scope="module", params=[None, "12-ply-dist"], ids=["no-book", "book"])
def agent(request: pytest.FixtureRequest) -> BitBully:
    """One agent per opening-book setting, shared by the tests in this module.

    Args:
        request (pytest.FixtureRequest): Selects the opening book.

    Returns:
        BitBully: The agent.
    """
    return BitBully(opening_book=request.param)


@pytest.mark.parametrize("moves", list(EXPECTED))
def test_score_all_moves(agent: BitBully, moves: str) -> None:
    """score_all_moves matches the reference for every legal column and omits full ones.

    Args:
        agent (BitBully): The solver.
        moves (str): The position as a move sequence.
    """
    expected = {col: score for col, score in enumerate(EXPECTED[moves]) if score is not None}
    assert agent.score_all_moves(Board(moves)) == expected


@pytest.mark.parametrize("moves", list(EXPECTED))
@pytest.mark.parametrize("first_guess", [0, -5, 3])
def test_score_move_any_first_guess(agent: BitBully, moves: str, first_guess: int) -> None:
    """score_move matches the reference, whatever the first guess for MTD(f).

    Args:
        agent (BitBully): The solver.
        moves (str): The position as a move sequence.
        first_guess (int): The first guess passed to MTD(f).
    """
    board = Board(moves)
    for col, expected in enumerate(EXPECTED[moves]):
        if expected is None:
            with pytest.raises(ValueError, match="full or invalid"):
                agent.score_move(board, col, first_guess)
        else:
            assert agent.score_move(board, col, first_guess) == expected, col


@pytest.mark.parametrize("moves", list(EXPECTED))
def test_best_move_is_a_best_column(agent: BitBully, moves: str) -> None:
    """best_move returns one of the columns with the highest reference score.

    Args:
        agent (BitBully): The solver.
        moves (str): The position as a move sequence.
    """
    scores = EXPECTED[moves]
    best = max(s for s in scores if s is not None)
    assert scores[agent.best_move(Board(moves))] == best
