#ifndef CONTEST_2022_CONFIG_H
#define CONTEST_2022_CONFIG_H

/* Units: speed cm/s, distance mm, time ms. */
#define C22_SPEED_Q1_CMPS              30.0f
#define C22_SPEED_Q2_CMPS              50.0f
#define C22_SPEED_Q3_MIN_CMPS          30.0f
#define C22_SPEED_Q3_DEFAULT_CMPS      50.0f
#define C22_SPEED_Q4_CMPS             100.0f

#define C22_FOLLOW_TARGET_MM           200U
#define C22_FOLLOW_TOLERANCE_MM         60U
#define C22_FOLLOW_EMERGENCY_MM         90U
#define C22_FOLLOW_MAX_CATCHUP_CMPS     35.0f
#define C22_FOLLOW_KP                     0.10f
#define C22_FOLLOW_KI                     0.00f
#define C22_FOLLOW_KD                     0.04f

#define C22_Q4_WAIT_TIME_MS            5000U
#define C22_RADIO_TIMEOUT_MS            500U
#define C22_RADIO_HEARTBEAT_MS          100U
#define C22_STOP_SYNC_LIMIT_MS         1000U
#define C22_CONTROL_PERIOD_MS            10U
#define C22_SAFE_TEST_MODE                 1U
#define C22_SAFE_MAX_SPEED_CMPS           15.0f
#define C22_LINE_SEARCH_SPEED_CMPS         8.0f
#define C22_LINE_LOST_STOP_TICKS          20U
#define C22_MARK_BOOT_GUARD_MS           1000U
#define C22_MARK_MIN_INTERVAL_MS         1000U
#define C22_MARK_MIN_DISTANCE_CM           20.0f
#define C22_RADIO_RUN_CONFIRM_FRAMES         2U

/* Keep zero until a real follower TOF driver is fitted and verified. */
#define C22_TOF_AVAILABLE                  0U

#endif
