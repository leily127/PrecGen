import subprocess
import sys

file = sys.argv[1]
CONFIG = sys.argv[2]

cmd = [
    "/home/lilei/software/llvm-project/build/bin/clang",
    "-Xclang", "-load", "-Xclang", "/home/lilei/workspace/20260114/Code-Transfer-Bench/plugins/TransformType.so",
    "-Xclang", "-plugin", "-Xclang", "trans-type",
    "-Xclang", "-plugin-arg-trans-type", "-Xclang", "-output-path",
    "-Xclang", "-plugin-arg-trans-type", "-Xclang", "./out/",
    "-Xclang", "-plugin-arg-trans-type", "-Xclang", "-input-config",
    "-Xclang", "-plugin-arg-trans-type", "-Xclang", CONFIG,
    "-I/home/lilei/software/gsl/include",
    file,
    "-c",  # 需要产出对象文件才能触发重写；如果不想生成 .o，可以保留 -c
]

print("Starting source-to-source transformation...")
subprocess.run(cmd, check=True)
print("Done. Transformed file should be in ./out/<原文件名>")
