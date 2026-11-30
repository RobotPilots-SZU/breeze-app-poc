#include "breeze/models/control.hpp"
#include "zephyr/syscalls/device.h"
#include <app/sensors/rc.hpp>
#include <drivers/remote.h>
#include <ramenx/async.hpp>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <cassert>
#include <cstdint>
#include <cstring>

namespace app::sensors
{
namespace
{
// TODO: 放进 KConfig
constexpr size_t FRAME_SIZE = 18;
constexpr size_t RX_CHUNK_SIZE = 36;
constexpr size_t RX_CHUNK_COUNT = 8;

struct RxChunk
{
	uint32_t Sequence;
	uint8_t Length;
	bool GapBefore;
	bool Reset;
	uint8_t Data[RX_CHUNK_SIZE];
};

/**
 * @brief 计算云台模式
 *
 * @param cur
 * @param prev
 * @return 非none表示有效值
 */
breeze::models::GimbalControlMode CalcGimbalMode(const rc_sensor_info_t& cur, const rc_sensor_info_t& prev)
{
	using breeze::models::GimbalControlMode;

	// 只响应左下右上
	if (cur.s1 != RC_SW_DOWN || cur.s2 != RC_SW_UP)
	{
		return GimbalControlMode::None;
	}

	// 驱动在波轮回中位后翻转 step. 使用其行程状态避免依赖单帧的值跳变
	// 因为是松手判定, 所以要检测的是回弹方向, 取值是反的.
	constexpr size_t WHEEL_DOWN_RELEASE_STEP = 1; // 驱动配置为负向行程
	constexpr size_t WHEEL_UP_RELEASE_STEP = 0;   // 驱动配置为正向行程
	if (cur.thumbwheel.step[WHEEL_UP_RELEASE_STEP] != prev.thumbwheel.step[WHEEL_UP_RELEASE_STEP])
	{
		return GimbalControlMode::Gyro;
	}
	if (cur.thumbwheel.step[WHEEL_DOWN_RELEASE_STEP] != prev.thumbwheel.step[WHEEL_DOWN_RELEASE_STEP])
	{
		return GimbalControlMode::Mechanical;
	}
	return GimbalControlMode::None;
}

} // namespace

struct RC::Impl
{
	using RxMessageQueue = ramen::MsgQueue<RxChunk, RX_CHUNK_COUNT, ramen::OverflowPolicy::DropOldest>;
	static constexpr float MAX_STICK_ANGLE = 90.0F;

	const device* Dev;
	rc_sensor_t LastSensor;

	RxMessageQueue RxQueue;

	uint32_t NextSequence = 0;
	uint32_t ExpectedSequence = 0;

	uint32_t LastRxTime = k_uptime_get_32();

	/**
	 * @brief 锁存的云台模式, 在遥控在线时有效
	 *
	 */
	breeze::models::GimbalControlMode LastGimbalMode = breeze::models::GimbalControlMode::Mechanical;

	uint8_t Frame[FRAME_SIZE]{};
	size_t FrameIndex = 0;

	void HandleFrame()
	{
		rc_sensor_t sensor;
		remote_read(Dev, &sensor);

		if (auto m = CalcGimbalMode(sensor.info, LastSensor.info); m != breeze::models::GimbalControlMode::None)
		{
			LastGimbalMode = m;
		}

		LastSensor = sensor;
	}

	/**
	 * @brief 根据右摇杆值获取姿态指令.
	 * @note 目前采用位移控制, 未进行积分
	 */
	breeze::models::Posture Posture() const
	{
		constexpr float CHANNEL_SCALE = MAX_STICK_ANGLE / 660.0F;
		const auto& info = LastSensor.info;
		return {
		    .Pitch = {static_cast<float>(info.ch1) * CHANNEL_SCALE},
		    .Roll = {0.0F},
		    .Yaw = {static_cast<float>(-info.ch0) * CHANNEL_SCALE},
		};
	}

	breeze::models::GimbalControlMode GimbalMode() const
	{
		return LastSensor.is_online ? LastGimbalMode : breeze::models::GimbalControlMode::None;
	}

	void Tick(RC& rc)
	{
		HandleFrame();
		if (LastSensor.is_online)
		{
			rc.OutPosture(Posture());
		}
	}
};

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
RC::RC(const device* remote)
    : InTick([this]() { _impl.Tick(*this); }),
      OutOnline([this](auto& out) { out = _impl.LastSensor.is_online; }),
      OutGimbalMode([this](auto& out) { out = _impl.GimbalMode(); }),
      _impl(*new (_storage) Impl{
          .Dev = remote,
      })
{
	assert(device_is_ready(remote));
	static_assert(sizeof(Impl) <= IMPL_SIZE);
}

} // namespace app::sensors
