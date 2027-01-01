import os
import pytest
import subprocess

def run_cli(*args, input_bytes=b""):
    return subprocess.run(
        [os.environ["DEVCADDY_EXE"], *map(str, args)],
        input=input_bytes,
        capture_output=True,
        timeout=5
    )


@pytest.mark.parametrize("ver", ["-v", "--version"])
def test_version(ver):
    result = run_cli(ver)
    expected = os.environ["DEVCADDY_VERSION"].encode("ascii")

    assert result.returncode == 0, result.stderr
    assert result.stdout.splitlines() == [expected]
    assert result.stderr == b""


@pytest.mark.parametrize("cmd", ["json"])
@pytest.mark.parametrize("action", ["format", "fmt"])
@pytest.mark.parametrize("param", ["-i", "--input"])
@pytest.mark.parametrize("value", ["demo.json"])
def test_json_format(cmd, action, param, value):
    result = run_cli(cmd, action, param, value)

    assert result.returncode == 0, result.stderr


@pytest.mark.parametrize("cmd", ["uuid"])
@pytest.mark.parametrize("action", ["generate", "gen", "g"])
@pytest.mark.parametrize("param", ["--count", "-c"])
@pytest.mark.parametrize("value", [1, 2, 4, 7, 9, 10])
def test_uuid_generate_pass(cmd, action, param, value):
    result = run_cli(cmd, action, param, value)

    assert result.returncode == 0, result.stderr


@pytest.mark.parametrize("cmd", ["uuid"])
@pytest.mark.parametrize("action", ["generate", "gen", "g"])
@pytest.mark.parametrize("param", ["--count", "-c"])
@pytest.mark.parametrize("value", [-1, 0, 11, 13, 100])
def test_uuid_generate_failed(cmd, action, param, value):
    result = run_cli(cmd, action, param, value)

    assert result.returncode != 0


def test_unknown_command():
    result = run_cli("unknown")

    assert result.returncode == 2, result.stderr
    assert result.stdout == b""
    assert result.stderr.decode("utf-8").strip()


def test_md5_encode_help_lists_input_group():
    result = run_cli("md5", "encode", "--help")
    assert result.returncode == 0, result.stderr
    assert b"--text" in result.stdout
    assert b"--file" in result.stdout


@pytest.mark.parametrize("args", [(), ("--text", "abc", "--file", "demo.txt")])
def test_md5_encode_requires_exactly_one_input(args):
    result = run_cli("md5", "encode", *args)
    assert result.returncode == 2, result.stderr
    assert b"Exactly 1" in result.stderr
