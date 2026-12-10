#pragma once
#include "json.h"
#include "movement_readback.h"
// True identifies an extended movement row, even if its observation is unavailable.
bool read_movement_value(const char* target,const char* key,MovementReadback& out);
bool read_tuning(const char* target,const char* key,double* value);
void change_tuning(const char* target,const char* key,double value,bool reset);
bool take_tuning(hfjson::Value& dest);

bool tuning_changed();

void recordMovementOutcome(const char* key,double requested,const MovementReadback& sample);
