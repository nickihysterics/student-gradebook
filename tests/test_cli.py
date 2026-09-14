"""Black-box CLI, persistence and CSV checks; no third-party Python packages."""
from contextlib import closing
import csv
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import unittest

APP = str(Path(sys.argv.pop(1)).resolve())


class CliTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="gradebook-cli-")
        self.addCleanup(self.temp.cleanup)
        self.cwd = Path(self.temp.name)

    def run_app(self, *args, stdin=""):
        return subprocess.run([APP, *args], input=stdin, text=True, encoding="utf-8",
                              cwd=self.cwd, capture_output=True, timeout=15)

    def test_demo_and_help_do_not_write_files(self):
        for arg in ("--demo", "--help", "--version"):
            result = self.run_app(arg)
            self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Иван Петров", self.run_app("--demo").stdout)
        self.assertEqual(list(self.cwd.iterdir()), [])

    def test_invalid_arguments(self):
        for args in (("--unknown",), ("--data-dir",), ("--demo", "--seed-demo")):
            self.assertNotEqual(self.run_app(*args).returncode, 0)
        self.assertEqual(list(self.cwd.iterdir()), [])

    def test_seed_export_and_reopen(self):
        args = ("--data-dir", "учебные данные", "--export-dir", "выгрузки")
        result = self.run_app("--seed-demo", *args)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotEqual(self.run_app("--seed-demo", *args).returncode, 0)
        result = self.run_app(*args, stdin="7\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        files = list((self.cwd / "выгрузки").glob("*.csv"))
        self.assertEqual(len(files), 4)
        students = self.cwd / "выгрузки/export_students.csv"
        self.assertTrue(students.read_bytes().startswith(b"\xef\xbb\xbf"))
        with students.open(encoding="utf-8-sig", newline="") as stream:
            rows = list(csv.reader(stream, delimiter=";"))
        self.assertEqual(len(rows), 5)
        self.assertEqual(rows[1][1], "Анна Смирнова")
        with closing(sqlite3.connect(self.cwd / "учебные данные/data_store.db", isolation_level=None)) as db:
            self.assertEqual(db.execute("SELECT count(*) FROM grades").fetchone()[0], 9)

    def test_crud_cascades_and_validation(self):
        # Groups -> create; students -> create in group; subject -> create; grade -> create.
        script = "2\n1\nИС-99\n0\n1\n1\nТестовый Студент\n1\n0\n3\n1\nC++\n0\n4\n1\n1\n1\n6\nnan\n5\n0\n0\n"
        result = self.run_app(stdin=script)
        self.assertEqual(result.returncode, 0, result.stderr)
        database = self.cwd / "data/data_store.db"
        with closing(sqlite3.connect(database, isolation_level=None)) as db:
            self.assertEqual(db.execute("SELECT value,attempt FROM grades").fetchall(), [(5, 1)])
        # Delete group: students remain, their group becomes NULL.
        self.assertEqual(self.run_app(stdin="2\n3\n1\n0\n0\n").returncode, 0)
        with closing(sqlite3.connect(database, isolation_level=None)) as db:
            self.assertEqual(db.execute("SELECT group_id FROM students").fetchall(), [(None,)])
        # Delete student: associated grades disappear.
        self.assertEqual(self.run_app(stdin="1\n3\n1\n0\n0\n").returncode, 0)
        with closing(sqlite3.connect(database, isolation_level=None)) as db:
            self.assertEqual(db.execute("SELECT count(*) FROM grades").fetchone()[0], 0)

    def test_documented_walkthrough(self):
        self.assertEqual(self.run_app("--seed-demo").returncode, 0)
        script = "6\n1\n0\n0\n5\n1\n5\n0\n4\n1\n2\n1\n4\n0\n5\n5\n0\n7\n0\n"
        result = self.run_app(stdin=script)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Пересдачи (последняя оценка < 3):\n  Нет.", result.stdout)
        with closing(sqlite3.connect(self.cwd / "data/data_store.db", isolation_level=None)) as db:
            self.assertEqual(db.execute("SELECT value, attempt FROM grades WHERE id=10").fetchone(), (4, 2))

    def test_corrupt_database_is_not_overwritten(self):
        (self.cwd / "data").mkdir()
        database = self.cwd / "data/data_store.db"
        content = b"this is not sqlite\x00"
        database.write_bytes(content)
        self.assertNotEqual(self.run_app(stdin="0\n").returncode, 0)
        self.assertEqual(database.read_bytes(), content)

    def test_incompatible_database_is_not_overwritten(self):
        (self.cwd / "data").mkdir()
        database = self.cwd / "data/data_store.db"
        with closing(sqlite3.connect(database, isolation_level=None)) as db:
            db.execute("CREATE TABLE groups(id INTEGER PRIMARY KEY, unexpected TEXT)")
            db.execute("INSERT INTO groups VALUES(1, 'preserve')")
        content = database.read_bytes()
        self.assertNotEqual(self.run_app(stdin="0\n").returncode, 0)
        self.assertEqual(database.read_bytes(), content)

    def test_export_failure_and_eof(self):
        self.assertEqual(self.run_app().returncode, 0)  # EOF must not spin forever.
        (self.cwd / "blocked").write_text("file, not directory")
        self.assertNotEqual(self.run_app("--export-dir", "blocked", stdin="7\n").returncode, 0)


if __name__ == "__main__":
    unittest.main()
