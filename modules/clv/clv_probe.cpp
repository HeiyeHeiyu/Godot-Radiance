#include "clv_probe.h"

#include "core/object/class_db.h"
#include "core/version.h"

String CLVProbe::ping() const {
	return "clv module alive";
}

int CLVProbe::add(int p_a, int p_b) const {
	return p_a + p_b;
}

Dictionary CLVProbe::info() const {
	Dictionary d;
	d["module"] = "clv";
	d["stage"] = "probe"; // 还没有实现，只是通道验证
	d["engine"] = VERSION_FULL_NAME;
	return d;
}

void CLVProbe::_bind_methods() {
	ClassDB::bind_method(D_METHOD("ping"), &CLVProbe::ping);
	ClassDB::bind_method(D_METHOD("add", "a", "b"), &CLVProbe::add);
	ClassDB::bind_method(D_METHOD("info"), &CLVProbe::info);
}
