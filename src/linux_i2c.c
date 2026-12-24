#include <unistd.h>
#include <stdint.h>
#include <string.h> 
#include <fcntl.h>          
#include <stdio.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <bme280_defs.h>

static void delay_us(uint32_t period, void *intf_ptr)
{
    (void)intf_ptr;
    usleep(period);
}

static int8_t i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    int fd = *(int *)intf_ptr;

    if (write(fd, &reg_addr, 1) != 1)
    {
        return -1;
    }

    if (read(fd, reg_data, len) != len)
    {
        return -1;
    }

    return 0;
}

static int8_t i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    int fd = *(int *)intf_ptr;
    uint8_t buf[32];    

    if (len > sizeof(buf) -1)
    {
        return -1;
    }

    buf[0] = reg_addr;
    memcpy(&buf[1], reg_data, len);

    if (write(fd, buf, len+1) != (ssize_t)(len+1))
    {
        return -1;
    }

    return 0;
}

int8_t interface_selection(struct bme280_dev *dev, int *fd)
{
    if (dev == NULL || fd == NULL)
    {
        return BME280_E_NULL_PTR;
    }

    *fd = open("/dev/i2c-1", O_RDWR);
    if (*fd < 0)
    {
        perror("open /dev/i2c-1");
        return BME280_E_COMM_FAIL;
    }

    if (ioctl(*fd, I2C_SLAVE, 0x76) < 0)
    {
        perror("ioctl I2C_SLAVE");
        close(*fd);
        *fd = -1;
        return BME280_E_COMM_FAIL;
    }

    dev->intf = BME280_I2C_INTF;
    dev->intf_ptr = fd;
    dev->read = i2c_read;
    dev->write = i2c_write;
    dev->delay_us = delay_us;

    return BME280_OK;
}

void print_result(const char *name, int8_t result)
{
    const char *msg;

    switch (result)
    {
        case BME280_OK:               return;   // success: print nothing
        case BME280_E_NULL_PTR:       msg = "null pointer (is a dev field missing?)"; break;
        case BME280_E_COMM_FAIL:      msg = "communication failed (check wiring and address)"; break;
        case BME280_E_INVALID_LEN:    msg = "invalid length"; break;
        case BME280_E_DEV_NOT_FOUND:  msg = "wrong chip ID (not a BME280?)"; break;
        default:                      msg = "other error, see bme280_defs.h"; break;
    }

    fprintf(stderr, "%s failed: %s (%d)\n", name, msg, result);
}