#!/usr/bin/python3
import time
import os
import struct
from sys import argv
from pymodbus import FramerType
#rom pymodbus.client.sync import ModbusSerialClient as ModbusClient
import pymodbus.client as ModbusClient
client = ModbusClient.ModbusSerialClient(framer_name=FramerType.RTU, port=argv[1], baudrate=9600, timeout=1)
client.connect()
NUM_SENSORS=1
while(1):
    os.system('clear')
    read = client.read_holding_registers(address = 1,count = 5+2*NUM_SENSORS,unit=1)
    print(read)
    #print("Serial Number: %d"%(read.registers[0] | read.registers[1]<<16 | read.registers[2]<<32 | read.registers[3]<<48))
    #print("S0 Value: %f"%(struct.unpack("<f", struct.pack("<I", read.registers[6] | read.registers[7]<<16))[0]))
    #print("S1 Value: %f"%(struct.unpack("<f", struct.pack("<I", read.registers[8] | read.registers[9]<<16))[0]))
    #print("S2 Value: %f"%(struct.unpack("<f", struct.pack("<I", read.registers[10] | read.registers[11]<<16))[0]))
    #print("S3 Value: %f"%(struct.unpack("<f", struct.pack("<I", read.registers[12] | read.registers[13]<<16))[0]))

    time.sleep(5)
client.close()
