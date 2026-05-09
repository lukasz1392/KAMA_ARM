
#include "data_model.h"
#include "kama.h"

#define CHARACTERISTIC {{1, 0.0}, {11, 2.3978952727983707}, {21, 3.044522437723423}, {31, 3.4339872044851463}, {41, 3.713572066704308}, {51, 3.9318256327243257}, {61, 4.110873864173311}, {71, 4.2626798770413155}, {81, 4.394449154672439}, {91, 4.51085950651685}, {101, 4.61512051684126}, {111, 4.709530201312334}, {121, 4.795790545596741}, {131, 4.875197323201151}, {141, 4.948759890378168}, {151, 5.017279836814924}, {161, 5.081404364984463}, {171, 5.14166355650266}, {181, 5.198497031265826}, {191, 5.25227342804663}, {201, 5.303304908059076}, {211, 5.351858133476067}, {221, 5.3981627015177525}, {231, 5.442417710521793}, {241, 5.484796933490655}, {251, 5.5254529391317835}, {261, 5.564520407322694}, {271, 5.602118820879701}, {281, 5.638354669333745}, {291, 5.673323267171493}, {301, 5.707110264748875}, {311, 5.739792912179234}, {321, 5.771441123130016}, {331, 5.802118375377063}, {341, 5.831882477283517}, {351, 5.860786223465865}, {361, 5.8888779583328805}, {371, 5.916202062607435}, {381, 5.942799375126701}, {391, 5.968707559985366}, {401, 5.993961427306569}, {411, 6.018593214496234}, {421, 6.042632833682381}, {431, 6.066108090103747}, {441, 6.089044875446846}, {451, 6.111467339502679}, {461, 6.133398042996649}, {471, 6.154858094016418}, {481, 6.175867270105761}, {491, 6.19644412779452}, {501, 6.2166061010848646}, {511, 6.236369590203704}, {521, 6.255750041753367}, {531, 6.274762021241939}, {541, 6.293419278846481}, {551, 6.311734809152915}, {561, 6.329720905522696}, {571, 6.3473892096560105}, {581, 6.364750756851911}, {591, 6.3818160174060985}, {601, 6.398594934535208}, {611, 6.415096959171596}, {621, 6.431331081933479}, {631, 6.447305862541213}, {641, 6.46302945692067}, {651, 6.478509642208569}, {661, 6.493753839851686}, {671, 6.508769136971682}, {681, 6.523562306149512}, {691, 6.53813982376767}, {701, 6.55250788703459}, {711, 6.566672429803241}, {721, 6.580639137284949}, {731, 6.594413459749778}, {741, 6.608000625296087}, {751, 6.621405651764134}, {761, 6.634633357861686}, {771, 6.647688373563329}, {781, 6.660575149839686}, {791, 6.673297967767654}, {801, 6.68586094706836}, {811, 6.698268054115413}, {821, 6.710523109452428}, {831, 6.7226297948554485}, {841, 6.734591659972948}, {851, 6.7464121285733745}, {861, 6.7580945044277305}, {871, 6.769641976852503}, {881, 6.78105762593618}, {891, 6.792344427470809}, {901, 6.803505257608338}, {911, 6.814542897259958}, {921, 6.825460036255307}, {931, 6.836259277277067}, {941, 6.846943139585379}, {951, 6.85751406254539}, {961, 6.8679744089702925}, {971, 6.878326468291325}, {981, 6.8885724595653635}, {991, 6.898714534329988}}
#define ALARMS {{"Overcurrent on CH0"}, {"Overcurrent on CH1"}, {"Overcurrent on CH2"}, {"Overcurrent on CH3"}, {"Low input voltage"}, {"Sensor 1 not communicating"}, {"Sensor 2 not communicating"}, {"Sensor 3 not communicating"}, {"Reverse flow"}, {"Flow rate above threshold"}, {"High level"}, {"Negative level reading"}, {"KAMA ch. error"}, {"Inter MCU comm. error"}, {"Watchdog interruption"}, {"Agg. flow above half range"}, {"Flow integration error"}}
#define KAMA_CHARACTERISTIC_LEN 128


system_conf_t system_conf;// RAM copy of the settings on FLASH
kama_ch_t kama_ch;// RAM copy of the settings on FLASH


/* Place an instance of the structure into the ".persistensystem_configurationt_data" section. This is specific to the TI compiler in CCS */
#pragma DATA_SECTION(flash_system_conf, ".system_configuration")
#pragma RETAIN(flash_system_conf) // Retain the variable even if not explicitly referenced
#pragma DATA_SECTION(flash_kama_ch, ".kama_ch")
#pragma RETAIN(flash_kama_ch) // Retain the variable even if not explicitly referenced




const kama_ch_t flash_kama_ch = 
{
	.characteristic = CHARACTERISTIC,// 
	.zero_flow_distance = 1000,// 
	.max_flow_distance = 2,// 
	.zero_flow_distance_bck_flow = 900,// 
	.water_level_alarm = 300,// 
	.aggregate_flow_int_step = 4,// 
	.len = 100,// 
	.crc = 9235,// 
};

const system_conf_t flash_system_conf = 
{
	.data_model_version = 1,// 
	.sensor_cfg[0] = {.sensor_en=1,.sensor_ID=1,.sensor_type=RS485,.modbus_sensor=SEED_101991041,.bytes_to_read=6,.byte_swap=0,},// 
	.sensor_cfg[1] = {.sensor_en=1,.sensor_ID=1,.sensor_type=RS485,.modbus_sensor=SEED_101991041,.bytes_to_read=6,.byte_swap=0,},// 
	.sensor_cfg[2] = {.sensor_en=1,.sensor_ID=1,.sensor_type=RS485,.modbus_sensor=SEED_101991041,.bytes_to_read=6,.byte_swap=0,},// 
	.filter[0] = {.a1=-1.56101808,.a2=0.64135154,.b0=0.02008337,.b1=0.04016673,.b2=0.02008337,},// 
	.filter[1] = {.a1=-1.56101808,.a2=0.64135154,.b0=0.02008337,.b1=0.04016673,.b2=0.02008337,},// 
	.filter[2] = {.a1=-1.56101808,.a2=0.64135154,.b0=0.02008337,.b1=0.04016673,.b2=0.02008337,},// 
	.sensor_assignment = {.level1=SNS_1,.level2=SNS_2,.flow_speed=SNS_3,},// 
	.alarm_labels = ALARMS,// 
	.timer_prd = {500, 1500, 2000, 5000, 300, 3000},// 
	.WatchdogTimeoutInSec = 5,// 
	.WatchdogCountInConfigMode = 120,// 
	.flow_agg_EEPROM = 0,// 
	.service_date_EEPROM = 512,// 
	.serial_number = {0, 0, 0, 0, 0, 0, 0},// 
	.modbus_var_len = {4, 2, 2, 2, 2, 2, 5},// 
	.modbus_ID = 10,// 
	.modbus_baud_rate = 9600,// 
	.crc = 25583,// 
};

