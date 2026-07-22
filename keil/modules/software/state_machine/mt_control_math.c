#include "mt_control_math.h"

float Speed_AbsFloat(float value)
{
	return (value >= 0.0f) ? value : -value;
}

float Speed_LimitFloat(float value, float low, float high)
{
	if (value < low) {
		return low;
	}
	if (value > high) {
		return high;
	}
	return value;
}
