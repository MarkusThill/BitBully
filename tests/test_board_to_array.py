"""Board.to_array in column-major and row-major layout."""

from bitbully import Board


def test_row_major_layout_top_row_first() -> None:
    """Row-major is 6 x 7, [row][column], with the top row first."""
    board = Board("33333111")
    rows = board.to_array(column_major_layout=False)
    assert len(rows) == 6
    assert all(len(row) == 7 for row in rows)
    assert rows[-1] == [0, 2, 0, 1, 0, 0, 0]  # bottom row
    assert rows[0] == [0] * 7  # top row
    assert Board().to_array(column_major_layout=False) == [[0] * 7 for _ in range(6)]


def test_row_major_is_the_transposed_column_major() -> None:
    """Row-major and column-major hold the same cells."""
    for seed in range(50):
        board, _ = Board.random_board(seed % 30, forbid_direct_win=False, seed=seed)
        columns = board.to_array()
        rows = board.to_array(column_major_layout=False)
        for c in range(7):
            for r in range(6):
                assert rows[5 - r][c] == columns[c][r]


def test_both_layouts_round_trip() -> None:
    """Board accepts both layouts and rebuilds the same position."""
    for seed in range(50):
        board, _ = Board.random_board(seed % 30, forbid_direct_win=False, seed=seed)
        assert Board(board.to_array()) == board
        assert Board(board.to_array(column_major_layout=False)) == board
