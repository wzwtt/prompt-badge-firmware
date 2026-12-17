import subprocess as s, pathlib as p, shutil
root=p.Path(__file__).resolve().parent
def run(tool,*args):
 name='riscv-none-elf-'+tool
 exe=shutil.which(name)
 if not exe: raise SystemExit(f'Missing {name}. Add the RISC-V toolchain bin directory to PATH.')
 s.run([exe,*args],cwd=root,check=True)
run('gcc','-E','-P','-x','c','-DMCU_PACKAGE=1','-DTARGET_MCU_LD=2','-DTARGET_MCU=CH32V203','lib/ch32fun.ld','-o','badge.ld')
run('gcc','-Os','-march=rv32imac','-mabi=ilp32','-misa-spec=2.2','-DCH32V20x=1','-DCH32V20x_D6','-I.','-Ilib','-ffunction-sections','-fdata-sections','-nostdlib','-Wl,--gc-sections','-Tbadge.ld','main.c','lib/ch32fun.c','fsusb.c','-lgcc','-o','badge.elf')
for fmt,ext in [('binary','bin'),('ihex','hex')]:run('objcopy','-O',fmt,'badge.elf','badge.'+ext)
run('size','badge.elf')
