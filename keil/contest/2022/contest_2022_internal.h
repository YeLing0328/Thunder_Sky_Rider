#ifndef CONTEST_2022_INTERNAL_H
#define CONTEST_2022_INTERNAL_H

#include "contest_2022.h"

void Contest2022_LeaderStart(Contest2022 *ctx);
void Contest2022_LeaderTick(Contest2022 *ctx);
void Contest2022_LeaderStop(Contest2022 *ctx);

void Contest2022_FollowerStart(Contest2022 *ctx);
void Contest2022_FollowerTick(Contest2022 *ctx);
void Contest2022_FollowerStop(Contest2022 *ctx);
void Contest2022_FollowerOnFrame(Contest2022 *ctx,
                                 const Contest2022RadioFrame *frame);

bool Contest2022_ApplyLineControl(Contest2022 *ctx, float speed_cmps);
float Contest2022_LimitSpeed(float speed_cmps);
uint32_t Contest2022_Now(const Contest2022 *ctx);
void Contest2022_EnterFault(Contest2022 *ctx, Contest2022Fault fault);

#endif
