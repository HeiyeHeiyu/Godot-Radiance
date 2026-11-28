#include "register_types.h"

#include "clv_probe.h"

#include "core/object/class_db.h" // GDREGISTER_CLASS 在这里，漏了就 C3861

void initialize_clv_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	GDREGISTER_CLASS(CLVProbe);
}

void uninitialize_clv_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
}
