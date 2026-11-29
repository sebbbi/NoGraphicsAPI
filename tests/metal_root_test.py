#!/usr/bin/env python3
"""Check that GPU_ROOT stays a constant-memory binding in optimized Metal AIR."""

from pathlib import Path
import re
import subprocess
import sys


def run(command, success=True):
    result = subprocess.run(list(map(str, command)), capture_output=True, text=True)
    if (result.returncode == 0) != success:
        raise RuntimeError(result.stdout + result.stderr)
    return result.stdout + result.stderr


def main():
    slang, output, sdk, target = sys.argv[1:]
    output = Path(output)
    output.mkdir(parents=True, exist_ok=True)
    include = Path(__file__).resolve().parents[1] / "include"
    for count in (4, 64):
        for alignment in (16, 64):
            name = f"root_{count}_{alignment}"
            source = output / (name + ".slang")
            metal = output / (name + ".metal")
            air = output / (name + ".ll")
            root = "GPU_ROOT(TestRoot, root);" if alignment == 16 else f"GPU_ROOT(TestRoot, root, {alignment});"
            source.write_text(
                '#include <NoGraphicsAPI/shader.slang>\n'
                f'struct TestRoot {{ float4 values[{count}]; uint index; uint3 padding; }};\n'
                f'{root}\nfloat4 fragmentMain() : SV_Target {{ return root.values[root.index]; }}\n')
            run([slang, source, "-target", "metal", "-DNOGRAPHICSAPI_METAL", "-entry", "fragmentMain", "-stage", "fragment",
                 "-fvk-use-c-layout", "-O3", "-I", include, "-o", metal])
            run(["xcrun", "-sdk", sdk, "metal", "-std=metal4.0", "-target", target, "-O2", "-S", "-emit-llvm", metal, "-o", air])
            text = air.read_text()
            if re.search(r"\balloca\b|\bmemcpy\b", text):
                raise RuntimeError(f"{name}: root data was copied to per-invocation storage")
            if not re.search(r"load <4 x float>.*addrspace\(2\).*align 16", text):
                raise RuntimeError(f"{name}: missing aligned vector load from constant memory")
            if "llvm.assume" not in text or not re.search(rf"and i64 .*?, {alignment - 1}\b", text):
                raise RuntimeError(f"{name}: declared root pointer alignment was lost")
            print(f"{name}: direct constant-memory load, no root copy, alignment retained")

    # The access property must still instantiate the existing root ABI check.
    source = output / "invalid_stride.slang"
    source.write_text('#include <NoGraphicsAPI/shader.slang>\nstruct BadRoot { uint value; };\n'
                      'GPU_ROOT(BadRoot, root);\nfloat4 fragmentMain() : SV_Target { return float4(root.value); }\n')
    diagnostic = run([slang, source, "-target", "metal", "-DNOGRAPHICSAPI_METAL", "-entry", "fragmentMain", "-stage", "fragment",
                      "-fvk-use-c-layout", "-I", include, "-o", output / "invalid.metal"], success=False)
    if "Root structs require a 16-byte stride" not in diagnostic:
        raise RuntimeError(diagnostic)
    print("Invalid root stride rejected")


if __name__ == "__main__":
    main()
