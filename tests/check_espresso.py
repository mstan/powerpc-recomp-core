"""Compile and execute Espresso output at formerly aliased addresses."""
from pathlib import Path
import subprocess
import sys

generator, compiler, core, work = sys.argv[1:]
work=Path(work); work.mkdir(parents=True,exist_ok=True)
source=work/'espresso.c'; executable=work/('espresso.exe' if sys.platform=='win32' else 'espresso')
subprocess.run([generator,str(source)],check=True)
subprocess.run([compiler,'-std=gnu11','-O2','-I'+str(Path(core)/'src'),str(source),
                str(Path(core)/'src/cpu/cpu.c'),'-o',str(executable),'-lm'],check=True)
subprocess.run([str(executable)],check=True)
