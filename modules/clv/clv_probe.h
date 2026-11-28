#pragma once

#include "core/object/ref_counted.h"

// 开洞探针：只证明「脚本层 → 模块 → C++」这条线是通的。
// 里面没有任何渲染逻辑，CLV 的真实实现将来从周边长出来。
class CLVProbe : public RefCounted {
	GDCLASS(CLVProbe, RefCounted);

protected:
	static void _bind_methods();

public:
	String ping() const;
	int add(int p_a, int p_b) const;
	Dictionary info() const;
};
