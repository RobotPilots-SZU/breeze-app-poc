#include "breeze/models/unit.hpp"
#include <app/sensors/rc.hpp>
#include <breeze/models/control.hpp>
#include <ramenx/time.hpp>
#include <zephyr/device.h>

ramen::FrameProvider<1024> frame{{.period = K_MSEC(14), .priority = 5, .name = "sensor_thread"}};
app::sensors::RC rc{DEVICE_DT_GET(DT_NODELABEL(remote_dt7))};

struct TracerInfo
{
	bool Online;
	breeze::models::GimbalControlMode ControlMode;
	breeze::models::Posture Posture;
} info;

struct RCTracer
{
	app::sensors::RC& Rc;
	TracerInfo& Info;

	ramen::Pushable<> InTick{[this]() {
		Rc.OutOnline(Info.Online);
		Rc.OutGimbalMode(Info.ControlMode);
	}};
	ramen::Pushable<breeze::models::Posture> InPosture{[this](const auto& posture) { Info.Posture = posture; }};

} rcTracer{.Rc = rc, .Info = info};

int main()
{
	frame.out >> rc.InTick;
	frame.out >> rcTracer.InTick;
	rc.OutPosture >> rcTracer.InPosture;

	frame.start();
	return 0;
}
