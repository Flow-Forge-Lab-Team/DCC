"""Run Unreal's exported Mac linker, metadata and bundle tasks outside UBA."""
import json
import os
import shlex
import subprocess
import sys

with open(sys.argv[1], encoding="utf-8") as stream:
    plan = json.load(stream)

done = set()
pending = list(plan["Actions"])
while pending:
    # The editor and game have separate plans. Respect each plan's dependency order.
    step = next(job for job in pending if done.issuperset(job["PrerequisiteActions"]))
    print("Native", step["Type"], flush=True)
    subprocess.run(
        [step["CommandPath"], *shlex.split(step["CommandArguments"])],
        cwd=step["WorkingDirectory"],
        env={**os.environ, **plan["Environment"]},
        check=True,
    )
    done.add(step["Id"])
    pending.remove(step)
