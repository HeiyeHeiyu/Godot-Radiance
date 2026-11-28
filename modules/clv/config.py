# 模块能否编译。目前恒为 True：这是开洞阶段的探针模块，不带平台相关代码。
# 将来若加入 GPU 侧实现，再按 platform 收敛。


def can_build(env, platform):
    return True


def configure(env):
    pass
