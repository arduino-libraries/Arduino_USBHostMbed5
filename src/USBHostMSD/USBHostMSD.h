/* mbed USBHost Library
 * Copyright (c) 2006-2013 ARM Limited
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef USBHOSTMSD_H
#define USBHOSTMSD_H

#include "USBHost/USBHostConf.h"

#if USBHOST_MSD

#include "USBHost/USBHost.h"
#include "FATFileSystem.h"
#include "BlockDevice.h"

/**
 * A class to communicate a USB flash disk
 */
class USBHostMSD : public IUSBEnumerator, public mbed::BlockDevice
{
public:
    /**
     * Constructor
     *
     * @param rootdir mount name
     */
    USBHostMSD();

    /**
     * Check if a MSD device is connected
     *
     * @return true if a MSD device is connected
     */
    bool connected();

    /**
     * Try to connect to a MSD device
     *
     * @return true if connection was successful
     */
    bool connect();
    virtual int init();
    virtual int deinit()
    {
        return mbed::BD_ERROR_OK;
    };
    virtual int read(void *buffer, mbed::bd_addr_t addr, mbed::bd_size_t size);
    virtual int program(const void *buffer, mbed::bd_addr_t addr, mbed::bd_size_t size);
    virtual int erase(mbed::bd_addr_t addr, mbed::bd_size_t size);
    virtual mbed::bd_size_t get_read_size() const;
    virtual mbed::bd_size_t get_program_size() const;
    virtual mbed::bd_size_t get_erase_size() const;
    virtual mbed::bd_size_t size() const;
    virtual const char *get_type() const;
    bool attach_detected_callback(void (*cbk)());
    bool attach_removed_callback(void (*cbk)());

protected:
    //From IUSBEnumerator
    virtual void setVidPid(uint16_t vid, uint16_t pid);
    virtual bool parseInterface(uint8_t intf_nb, uint8_t intf_class, uint8_t intf_subclass, uint8_t intf_protocol); //Must return true if the interface should be parsed
    virtual bool useEndpoint(uint8_t intf_nb, ENDPOINT_TYPE type, ENDPOINT_DIRECTION dir); //Must return true if the endpoint will be used


private:
    USBHost * host = nullptr;
    USBDeviceConnected * dev;
    bool dev_connected;
    USBEndpoint * bulk_in;
    USBEndpoint * bulk_out;
    uint8_t nb_ep;

    // Bulk-only CBW
    typedef struct {
        uint32_t Signature;
        uint32_t Tag;
        uint32_t DataLength;
        uint8_t  Flags;
        uint8_t  LUN;
        uint8_t  CBLength;
        uint8_t  CB[16];
    } PACKED CBW;

    // Bulk-only CSW
    typedef struct {
        uint32_t Signature;
        uint32_t Tag;
        uint32_t DataResidue;
        uint8_t  Status;
    } PACKED CSW;

    CBW cbw;
    CSW csw;

    // Tag of the last command, the device returns it in the CSW
    uint32_t tag = 0;

    // True if the last reset recovery failed: the device may still be waiting for the data of an earlier command
    bool reset_failed;

    /**
     * Send a SCSI command: CBW, data stage (if any) and CSW. After an error, a reset recovery is performed if the
     * device may be out of step. The command itself is not repeated.
     *
     * @param cmd SCSI command, or NULL for a command with only zeros (TEST UNIT READY)
     * @param cmd_len length of the command
     * @param flags direction of the data stage: DEVICE_TO_HOST or HOST_TO_DEVICE
     * @param data buffer for the data stage, or NULL if there is none
     * @param transfer_len length of the data stage
     *
     * @return 0 if the device reported success, -1 on any error
     */
    int SCSITransfer(uint8_t * cmd, uint8_t cmd_len, int flags, uint8_t * data, uint32_t transfer_len);
    int testUnitReady();
    int readCapacity();
    int inquiry(uint8_t lun, uint8_t page_code);
    int SCSIRequestSense();
    int dataTransfer(uint8_t * buf, uint32_t block, uint8_t nbBlock, int direction);
    int checkResult(uint8_t res, USBEndpoint * ep);

    /**
     * Perform a reset recovery (USB Mass Storage Class Bulk-Only Transport 1.0, 5.3.4): a Bulk-Only Mass Storage
     * Reset request, then clear the halt of both bulk endpoints and reset their data toggles.
     *
     * The device drops the command it was processing and waits for a new CBW. Without it, a device that is still
     * waiting for the data of a failed write stores the next CBW as that data.
     *
     * If a request fails, reset_failed stays set, and SCSITransfer() tries the recovery again before it sends
     * the next command.
     *
     * @return true if the device is ready for a new CBW, false if a request failed or the device is gone
     */
    bool resetRecovery();

    int getMaxLun();

    int blockSize;
    uint32_t blockCount;

    int msd_intf;
    bool msd_device_found;
    bool disk_init;

    void init_usb();

};

#endif

#endif
