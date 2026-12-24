#include "stdio.h"
#include "bme280.h"
#include "linux_i2c.h"

static int fd;
static uint32_t period;


#define SAMPLE_COUNT  UINT8_C(4)

int8_t initBME280(struct bme280_dev *dev)
{
    int result;
    struct bme280_settings settings;
    
    result = interface_selection(dev, &fd);
    if (result != BME280_OK)
    {
        print_result("bme280_interface_selection", result);
        return result;
    }

    result = bme280_init(dev);
    if (result != BME280_OK)
    {
        print_result("bme280_init", result);
        return result;
    }

    result = bme280_get_sensor_settings(&settings, dev);
    if (result != BME280_OK)
    {
        print_result("bme280_get_sensor_settings", result);
        return result;
    }

    /* Configuring the over-sampling rate, filter coefficient and standby time */
    /* Overwrite the desired settings */
    settings.filter = BME280_FILTER_COEFF_2;

    /* Over-sampling rate for humidity, temperature and pressure */
    settings.osr_h = BME280_OVERSAMPLING_1X;
    settings.osr_p = BME280_OVERSAMPLING_1X;
    settings.osr_t = BME280_OVERSAMPLING_1X;

    /* Setting the standby time */
    settings.standby_time = BME280_STANDBY_TIME_0_5_MS;

    result = bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, dev);
    if (result != BME280_OK)
    {
        print_result("bme280_set_sensor_settings", result);
        return result;
    }

    result = bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, dev);
    if (result != BME280_OK)
    {
        print_result("bme280_set_sensor_mode", result);
        return result;
    }

    result = bme280_cal_meas_delay(&period, &settings);
    if (result != BME280_OK)
    {
        print_result("bme280_cal_meas_delay", result);
        return result;
    }

    return result;
}


/*!
 *  @brief This internal API is used to get compensated data.
 */
static int8_t get_data(uint32_t period, struct bme280_dev *dev, struct bme280_data* comp_data)
{
    int8_t rslt = BME280_E_NULL_PTR;
    int8_t idx = 0;
    uint8_t status_reg;

    while (idx < SAMPLE_COUNT)
    {
        rslt = bme280_get_regs(BME280_REG_STATUS, &status_reg, 1, dev);
        if (rslt != BME280_OK)
        {
            print_result("bme280_get_regs", rslt);
            return rslt;
        }

        if (status_reg & BME280_STATUS_MEAS_DONE)
        {
            /* Measurement time delay given to read sample */
            dev->delay_us(period, dev->intf_ptr);

            /* Read compensated data */
            rslt = bme280_get_sensor_data(BME280_ALL, comp_data, dev);
            if (rslt != BME280_OK)
            {
                print_result("bme280_get_sensor_data", rslt);
                return rslt;
            }

#ifndef BME280_DOUBLE_ENABLE
            comp_data.temperature = comp_data->temperature / 100;
            comp_data.pressure = comp_data->pressure / 100;
            comp_data.humidity = comp_data->humidity / 100;
#endif
            idx++;
        }
    }

    return rslt;
}


int main(void)
{
    int8_t result;
    struct bme280_dev dev = {0};
    struct bme280_data comp_data;

    result = initBME280(&dev);
    if (result != BME280_OK)
    {
        print_result("initBME280", result);
        return -1;
    }

    
    for (int i = 0; i<10; i++)
    {        
        result = get_data(period, &dev, &comp_data);
        if (result != BME280_OK)
        {
            print_result("get_data", result);
            return -1;
        }

        double f = ((comp_data.temperature * 9.0) / 5.0) + 32.0;
        
#ifdef BME280_DOUBLE_ENABLE
        printf("Temperature:   %lf deg F\n", f);
        printf("Pressure:  %lf Pa\n", comp_data.pressure);
        printf("Humidity:   %lf %%RH\n", comp_data.humidity);
#else
        printf("Temperature:   %ld deg F\n", (long int)f);
        printf("Pressure:   %ld Pan", (long int)comp_data.pressure);
        printf("Humidity:   %ldRH", (long int)comp_data.humidity);
#endif //BME280_DOUBLE_ENABLE
    }
    
}