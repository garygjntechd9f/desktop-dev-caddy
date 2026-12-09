import os
import subprocess

def run_cli(*args, input_bytes=b""):
    return subprocess.run(
        [os.environ["DEVCADDY_ExE"], *args],
        input=input_bytes,
        capture_output=True,
        timeout=5
    )

def test_version():
    result = run_cli("--version")
    expected = os.environ["DEVCADDY_VERSION"].encode("ascii")

    assert result.returncode == 0, result.stderr
    assert result.stdout.splitlines() == [expected]
    assert result.stderr == b""

def test_unknown_command():
    result = run_cli("unknown")

    assert result.returncode == 2, result.stderr
    assert result.stdout == b""
    assert result.stderr.decode("utf-8").strip()