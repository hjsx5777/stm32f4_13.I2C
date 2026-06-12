#include <stdint.h>
#include "stm32f4xx.h"

int main(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE); // 打开I2C1时钟

	// GPIO初始化
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_OD; // 开漏输出
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStruct.GPIO_Speed = GPIO_High_Speed;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOB, &GPIO_InitStruct);
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource6, GPIO_AF_I2C1); // 将PB6和PB7复用配置为I2C1的SCL和SDA功能
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource7, GPIO_AF_I2C1);

	// I2C初始化
	I2C_InitTypeDef I2C_InitStruct;
	I2C_StructInit(&I2C_InitStruct);
	I2C_InitStruct.I2C_Ack = I2C_Ack_Enable;							   // 使能ACK应答
	I2C_InitStruct.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit; // 使用7位地址模式
	I2C_InitStruct.I2C_ClockSpeed = 100ul * 1000ul;						   // 设置I2C时钟频率为100kHz，初始化之前必须打开apb1时钟，stm32f4系列时钟频率为168mhz，apb1总线时钟频率经过4分频后为42mhz，apb2总线时钟频率经过2分频后为84mhz，i2c时钟频率不能超过apb1总线时钟频率的1/4，因为内部的apb1时钟需要采样i2c的数据，必须保证apb1的速度比i2c快得多，因此最大支持42mhz/4=10.5mhz的i2c时钟频率，设置为100kHz是常见的标准模式，适用于大多数应用场景
	I2C_InitStruct.I2C_DutyCycle = I2C_DutyCycle_2;						   // 设置I2C占空比为2：1（低电平：高电平），在100khz模式下硬件会自动调整时钟占空比为1:1，设置为2：1即可，在400kHz模式下需要设置为2：1，因为400khz模式下时钟频率较高，设置为2：1可以提供更长的低电平时间，确保数据稳定传输
	I2C_InitStruct.I2C_Mode = I2C_Mode_I2C;								   // 设置I2C工作模式为I2C模式
	I2C_InitStruct.I2C_OwnAddress1 = 0x00;								   // 设置I2C设备的自身地址（如果需要作为从设备使用）
	I2C_Init(I2C1, &I2C_InitStruct);
	I2C_Cmd(I2C1, ENABLE);

	// 发送数据
	I2C_AcknowledgeConfig(I2C1, ENABLE); // 使能ACK应答，确保在接收数据时能够正确发送ACK信号，告知主设备已经成功接收数据并准备好接收下一字节数据，虽然本程序中没有接收数据，但在I2C通信中，ACK应答是非常重要的机制，确保通信的可靠性和稳定性，因此即使在发送数据的场景下，也建议启用ACK应答，以便在需要时能够正确处理接收数据的情况
	I2C_GenerateSTART(I2C1, ENABLE);	 // 发送起始条件，通知I2C总线上的所有设备即将开始通信，主设备在发送起始条件后会等待总线空闲，然后开始发送数据或地址信息，起始条件是I2C通信的第一步
	while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT))
		;														// 等待起始条件发送完成，进入主模式选择阶段，主设备在发送起始条件后会等待总线空闲，然后开始发送数据或地址信息，I2C_EVENT_MASTER_MODE_SELECT事件表示主设备已经成功发送起始条件，并且已经进入主模式选择阶段，此时主设备可以开始发送数据或地址信息
	I2C_Send7bitAddress(I2C1, 0xAB, I2C_Direction_Transmitter); // 发送从设备地址和传输方向，0xAB是从设备的7位地址，I2C_Direction_Transmitter表示主设备将要发送数据给从设备，主设备在发送从设备地址和传输方向后会等待从设备的ACK应答，以确认从设备已经准备好接收数据.此处的从设备地址0xAB是一个示例地址，实际应用中需要根据具体的从设备地址进行设置，确保与从设备的地址匹配，以便正确通信
	while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
		;					  // 等待从设备地址和传输方向发送完成，进入主发送模式，主设备在发送从设备地址和传输方向后会等待从设备的ACK应答，以确认从设备已经准备好接收数据，I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED事件表示主设备已经成功发送从设备地址和传输方向，并且已经进入主发送模式，此时主设备可以开始发送数据
	I2C_SendData(I2C1, 0x00); // 发送数据0x00，此处发送的数据0x00是一个示例数据，实际应用中需要根据具体的通信需求进行设置，确保发送的数据符合从设备的要求，以便正确通信。应用层上，这里的0x00可以是一个命令、一个寄存器地址或者一个数据值，具体含义取决于从设备的协议和应用场景。
	while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
		;							// 等待数据发送完成，主设备在发送数据后会等待从设备的ACK应答，以确认从设备已经成功接收数据，I2C_EVENT_MASTER_BYTE_TRANSMITTED事件表示主设备已经成功发送数据，并且已经收到从设备的ACK应答，此时主设备可以继续发送下一字节数据或结束通信
	I2C_GenerateSTOP(I2C1, ENABLE); // 发送停止条件，通知I2C总线上的所有设备通信结束，主设备在发送停止条件后会释放总线，允许其他设备开始通信，停止条件是I2C通信的最后一步。

	while (1)
		;
}
