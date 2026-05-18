import os
import sys

sys.path.append(os.path.dirname("ss2hcsp"))

# print(sys.path)

from ss2hcsp.hcsp.hcsp import HCSPOutput
from ss2hcsp.hcsp.parser import parse_module_file
from ss2hcsp.hcsp.simulator import SimInfo, exec_parallel
from ss2hcsp.ros2.ros2func import ros2func, Pos

if __name__ == "__main__":
    with open("./hcsp", "r", encoding="UTF-8") as f:
        text = f.read()
    infos = parse_module_file(text)
    outputs = []
    sim_infos = []
    for info in infos:
        procedures = dict()
        functions = dict()
        for proc in info.procedures:
            procedures[proc.name] = proc
        sim_infos.append(SimInfo(info.name, info.hp, procedures=procedures, functions=functions,
                                 outputs=info.outputs))

    start = Pos(10, 10, 1)
    end = Pos(447, 263, 5)
    ros2func_external = ros2func(start, end)
    res = exec_parallel(sim_infos, num_steps=400000, external=ros2func_external)

