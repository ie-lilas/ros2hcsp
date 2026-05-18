import math
from queue import PriorityQueue

from ss2hcsp.hcsp.simulator import SimulatorExternal


class Pos:
    def __init__(self, x, y, theta):
        self.x = x
        self.y = y
        self.theta = theta


class Node:
    def __init__(self, pos, f, g, pre):
        self.pos = pos
        self.f = f
        self.g = g
        self.pre = pre

    def __lt__(self, other):
        return self.f + self.g < other.f + other.g


class MapServer:
    def __init__(self, map_path, scale):
        self.dx = [1, 1, 0, -1, -1, -1, 0, 1]
        self.dy = [0, 1, 1, 1, 0, -1, -1, -1]
        self.mp = self.read_map(map_path, scale)
        self.X = len(self.mp) - 1
        self.Y = len(self.mp[0]) - 1

    # 碰撞检测
    def is_collision(self, pos: Pos, r, safe_margin) -> bool:
        x = pos.x
        y = pos.y
        R = r + safe_margin
        R_2 = R ** 2
        min_x = max(0, x - R)
        max_x = min(self.X, x + R)
        min_y = max(0, y - R)
        max_y = min(self.Y, y + R)
        for i in range(min_x, max_x + 1):
            for j in range(min_y, max_y + 1):
                if (x - i) ** 2 + (y - j) ** 2 <= R_2:
                    if self.mp[i][j] == 1:
                        return True
        return False

    # 基于 A* 的路径规划
    def path_plan(self, start_pos: Pos, end_pos: Pos, r, safe_margin):
        if self.is_collision(start_pos, r, safe_margin):
            return []
        if self.is_collision(end_pos, r, safe_margin):
            return []
        print("planning path")

        def cost(pos):
            return abs(end_pos.x - pos.x) + abs(end_pos.y - pos.y)

        vis = [[[False for _ in range(8)] for _ in range(self.Y + 1)] for _ in range(self.X + 1)]
        print(self.X, self.Y)
        q = PriorityQueue()
        q.put(Node(start_pos, 0, cost(start_pos), None))
        found = None
        while q.qsize() > 0:
            u = q.get()
            if self.is_collision(u.pos, r, safe_margin):
                continue
            if vis[u.pos.x][u.pos.y][u.pos.theta]:
                continue
            vis[u.pos.x][u.pos.y][u.pos.theta] = True
            if u.pos.x == end_pos.x and u.pos.y == end_pos.y and u.pos.theta == end_pos.theta:
                found = u
                break
            # 直行
            npos = Pos(u.pos.x + self.dx[u.pos.theta], u.pos.y + self.dy[u.pos.theta], u.pos.theta)
            flag = False
            if npos.x < 0 or npos.x > self.X:
                flag = True
            if npos.y < 0 or npos.y > self.Y:
                flag = True
            if self.is_collision(npos, r, safe_margin):
                flag = True
            if flag == False:
                nf = u.f + 1
                v = Node(npos, nf, cost(npos), u)
                q.put(v)
            # 旋转
            npos = Pos(u.pos.x, u.pos.y, (u.pos.theta + 1) % 8)
            q.put(Node(npos, nf, cost(npos), u))
            npos = Pos(u.pos.x, u.pos.y, (u.pos.theta + 7) % 8)
            q.put(Node(npos, nf, cost(npos), u))
        if found != None:
            print("path find!")
            ans = []
            u = found
            while u != None:
                pos = u.pos
                ans.append({'x': pos.x, 'y': pos.y, 'theta': pos.theta})
                u = u.pre
            ans.reverse()

            ret = []
            ret.append(ans[0])
            for i in range(len(ans)):
                if i - 1 >= 0 and i + 1 <= len(ans) - 1:
                    if ans[i - 1]['theta'] == ans[i]['theta'] and ans[i + 1]['theta'] == ans[i]['theta']:
                        pass
                    elif (ans[i - 1]['x'] == ans[i]['x'] and ans[i + 1]['x'] == ans[i]['x'] and
                          ans[i - 1]['y'] == ans[i]['y'] and ans[i + 1]['y'] == ans[i]['y']):
                        pass
                    else:
                        ret.append(ans[i])
            ret.append(ans[-1])
            ans = []
            for i in range(len(ret)):
                ans.append({'x': ret[i]['x'], 'y': ret[i]['y'], 'theta': ret[i]['theta'] * math.pi / 4})
            print(ans)
            return ans
        else:
            return []

    # 读取 pgm 地图
    def read_map(self, path, scale):
        with open(path, 'rb') as f:
            assert f.readline().strip() == b'P5'
            while True:
                line = f.readline().strip()
                if not line.startswith(b'#'):
                    break
            w, h = map(int, line.split())
            data = list(f.read())
            binary = []
            for y in range(h):
                row = []
                for x in range(w):
                    val = data[y * w + x]
                    row.append(0 if val > 0 else 1)
                scaled_row = []
                for num in row:
                    scaled_row += [num] * scale
                for _ in range(scale):
                    binary.append(scaled_row)
        return binary


class Robot:
    def __init__(self, start_pos, end_pos, r, safe_margin, v_max, omega_max):
        self.start_pos = start_pos
        self.end_pos = end_pos
        self.r = r
        self.safe_margin = safe_margin
        self.path = []
        self.pos_idx = 0
        self.v_max = v_max * 0.001  # 以毫秒为单位
        self.v_min = 5 * 0.001
        self.omega_max = omega_max * 0.001
        self.omega_min = 0.1 * 0.001
        self.delta_dis = 0.5  # 需要满足 10 * v_max <= 2 * delta_dis
        self.delta_angle = math.pi / 1800  # 需要满足 10 * omega_max <= 2 * delta_angle
        self.time_step = 10

    def get_start_pos(self):
        return {'x': self.start_pos.x, 'y': self.start_pos.y, 'theta': self.start_pos.theta * math.pi / 4}

    def get_end_pos(self):
        return {'x': self.end_pos.x, 'y': self.end_pos.y, 'theta': self.end_pos.theta * math.pi / 4}

    def get_info(self):
        return {'r': self.r, 'safe_margin': self.safe_margin}

    def get_vel(self, pos):
        if len(self.path) == 0 or self.pos_idx == len(self.path):
            return {'v': 0, 'omega': 0}
        else:
            nx = pos.x
            ny = pos.y
            ntheta = pos.theta

            # print(nx, ny, ntheta)

            # # 根据目标点设置速度和角速度
            # if self.pos_idx == len(self.path) - 1:
            #     return {'v': 0, 'omega': 0}
            # else:
            #     print(self.path[self.pos_idx + 1])
            #     if (nx - self.path[self.pos_idx + 1]['x']) ** 2 + (
            #             ny - self.path[self.pos_idx + 1]['y']) ** 2 > self.delta_dis ** 2:
            #         return {'v': max(min(self.v_max, math.sqrt((nx - self.path[self.pos_idx + 1]['x']) ** 2 + (
            #                 ny - self.path[self.pos_idx + 1]['y']) ** 2) / self.time_step), self.v_min), 'omega': 0}
            #     elif abs(ntheta - self.path[self.pos_idx + 1]['theta']) > self.delta_angle:
            #         angle1 = ntheta
            #         angle2 = self.path[self.pos_idx + 1]['theta']
            #         if angle1 > angle2:
            #             return {'v': 0,
            #                     'omega': -max(min(self.omega_max, (angle1 - angle2) / self.time_step), self.omega_min)}
            #         else:
            #             return {'v': 0,
            #                     'omega': max(min(self.omega_max, (angle2 - angle1) / self.time_step), self.omega_min)}
            #     else:
            #         self.pos_idx += 1
            #         return self.get_vel(pos)

            def diff_angle(angle1, angle2):
                angle1 = (angle1 % (2 * math.pi) + 2 * math.pi) % (2 * math.pi)
                angle2 = (angle2 % (2 * math.pi) + 2 * math.pi) % (2 * math.pi)
                return ((angle1 - angle2) % (2 * math.pi) + 2 * math.pi) % (2 * math.pi)

            print(nx, ny, ntheta)
            # 根据目标点设置速度和角速度
            if self.pos_idx == len(self.path) - 1:
                return {'v': 0, 'omega': 0}
            else:
                print(self.path[self.pos_idx + 1])
                if (nx - self.path[self.pos_idx + 1]['x']) ** 2 + (
                        ny - self.path[self.pos_idx + 1]['y']) ** 2 > self.delta_dis ** 2:
                    if ((nx + 0.001 * math.cos(ntheta) - self.path[self.pos_idx + 1]['x']) ** 2 + (
                            ny + 0.001 * math.sin(ntheta) - self.path[self.pos_idx + 1]['y']) ** 2
                            < (nx - self.path[self.pos_idx + 1]['x']) ** 2 + (
                                    ny - self.path[self.pos_idx + 1]['y']) ** 2):
                        return {'v': max(min(self.v_max, math.sqrt((nx - self.path[self.pos_idx + 1]['x']) ** 2 + (
                                ny - self.path[self.pos_idx + 1]['y']) ** 2) / self.time_step), self.v_min), 'omega': 0}
                    else:
                        return {'v': -max(min(self.v_max, math.sqrt((nx - self.path[self.pos_idx + 1]['x']) ** 2 + (
                                ny - self.path[self.pos_idx + 1]['y']) ** 2) / self.time_step), self.v_min), 'omega': 0}
                elif diff_angle(ntheta, self.path[self.pos_idx + 1]['theta']) > self.delta_angle:
                    angle1 = ntheta
                    angle2 = self.path[self.pos_idx + 1]['theta']
                    angle1 = (angle1 % (2 * math.pi) + 2 * math.pi) % (2 * math.pi)
                    angle2 = (angle2 % (2 * math.pi) + 2 * math.pi) % (2 * math.pi)
                    if angle1 > angle2:
                        if angle1 - angle2 > math.pi:
                            return {'v': 0, 'omega': max(min(self.omega_max, (angle1 - angle2) / self.time_step), self.omega_min)}
                        else:
                            return {'v': 0, 'omega': -max(min(self.omega_max, (angle1 - angle2) / self.time_step), self.omega_min)}
                    else:
                        if angle2 - angle1 > math.pi:
                            return {'v': 0, 'omega': -max(min(self.omega_max, (angle2 - angle1) / self.time_step), self.omega_min)}
                        else:
                            return {'v': 0, 'omega': max(min(self.omega_max, (angle2 - angle1) / self.time_step), self.omega_min)}
                else:
                    self.pos_idx += 1
                    return self.get_vel(pos)

    def set_path(self, path):
        self.path = path


class ros2func(SimulatorExternal):
    def __init__(self, start_pos, end_pos):
        self.name = "ros2func"
        self.operations = ("get_start_pos", "get_end_pos", "get_info", "get_vel", "set_path", "is_collision",
                           "gen_path")
        self.robot = Robot(start_pos, end_pos, 5, 3, 100, 1.5)
        self.mapserver = MapServer("ss2hcsp/ros2/maps/map.pgm", 2)

    def exec(self, operation_name: str, args: list):
        if operation_name == "get_start_pos":
            assert len(args) == 0
            return self.robot.get_start_pos()
        elif operation_name == "get_end_pos":
            assert len(args) == 0
            return self.robot.get_end_pos()
        elif operation_name == "get_info":
            assert len(args) == 0
            return self.robot.get_info()
        elif operation_name == "get_vel":
            assert len(args) == 1
            pos = Pos(args[0]['x'], args[0]['y'], args[0]['theta'])
            cmd = self.robot.get_vel(pos)
            return cmd
        elif operation_name == "set_path":
            assert len(args) == 1
            path = args[0]['path']
            print("path set ok")
            self.robot.set_path(path)
        elif operation_name == "is_collision":
            assert len(args) == 3
            pos = Pos(args[0]['x'], args[0]['y'], int(args[0]['theta'] / (math.pi / 4)))
            r = args[1]
            safe_margin = args[2]
            ret = self.mapserver.is_collision(pos, r, safe_margin)
            assert not ret
            return ret
        elif operation_name == "gen_path":
            assert len(args) == 4
            a = Pos(args[0]['x'], args[0]['y'], int(args[0]['theta'] / (math.pi / 4)))
            b = Pos(args[1]['x'], args[1]['y'], int(args[1]['theta'] / (math.pi / 4)))
            r = args[2]
            safe_margin = args[3]
            return self.mapserver.path_plan(a, b, r, safe_margin)
        else:
            return None
