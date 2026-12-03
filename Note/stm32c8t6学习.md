### Tips

#### 1.如果接线都正常，电路上还是没电，考虑一下面包板插紧了没

#### 2.出现No target connected

![image-20261107131052887](stm32c8t6学习.assets/image-20261107131052887-179402825484113.png)



如果是烧录后出现的就是新烧录的程序把swd口屏蔽了

解决方法：按住reset，再点击download，再松开reset。原理就是在程序运行到SWD引脚占用之前，把新的程序烧录进去，抢个时间差。但是这招不是每次都管用，有概率性失败。



### STM32 GPIO 8 种模式详细表

| 序号 | 模式名称     | HAL 库宏定义        | 上下拉配置           | 典型通信外设场景                                   | 注意事项                                     |
| :--- | :----------- | :------------------ | :------------------- | :------------------------------------------------- | :------------------------------------------- |
| 1    | 浮空输入     | GPIO_MODE_INPUT     | GPIO_NOPULL          | 一般通信少用；部分外设的信号输入外部已经带偏置电阻 | 悬空电平容易飘，通信不推荐                   |
| 2    | 上拉输入     | GPIO_MODE_INPUT     | GPIO_PULLUP          | 按键、部分中断信号；**通信本身不使用该模式**       | 默认高，外部拉低有效                         |
| 3    | 下拉输入     | GPIO_MODE_INPUT     | GPIO_PULLDOWN        | 极少用于通信                                       | 默认低，外部拉高有效                         |
| 4    | 模拟输入     | GPIO_MODE_ANALOG    | GPIO_NOPULL          | ADC，**不用于数字通信**                            | 无法读取高低电平                             |
| 5    | 推挽输出     | GPIO_MODE_OUTPUT_PP | GPIO_NOPULL / PULLUP | RS485 DE/RE 方向引脚、片选 CS（SPI 的 CSB）、LED   | 软件控制 IO，不能线与，对打会短路            |
| 6    | 开漏输出     | GPIO_MODE_OUTPUT_OD | GPIO_PULLUP          | 不推荐给外设，只适合软件模拟 I2C（bit-bang）       | 硬件 I2C 优先选复用开漏                      |
| 7    | 复用推挽输出 | GPIO_MODE_AF_PP     | GPIO_NOPULL          | **USART TX/RX、SPI SCK/MOSI/MISO、CAN_TX、CAN_RX** | 引脚交给外设硬件接管，不用 HAL_GPIO_WritePin |
| 8    | 复用开漏输出 | GPIO_MODE_AF_OD     | GPIO_PULLUP          | **硬件 I2C SCL、SDA**                              | 线与特性，支撑 I2C 多主机仲裁                |



### 传感器

#### 1.上拉电阻和下拉电阻

上拉——低电平有效

下拉——高电平有效

```c
while (1)
{
    if (HAL_GPIO_ReadPin(GPIOB, KEY1_Pin) == GPIO_PIN_RESET)   // KEY1 按下
    {
        /* 共阴：高电平点亮 */
        HAL_GPIO_WritePin(GPIOA, LED_R_Pin|LED_G_Pin|LED_B_Pin, GPIO_PIN_SET);
    }
    else if (HAL_GPIO_ReadPin(GPIOB, KEY2_Pin) == GPIO_PIN_RESET) // KEY2 按下
    {
        /* 共阴：低电平熄灭 */
        HAL_GPIO_WritePin(GPIOA, LED_R_Pin|LED_G_Pin|LED_B_Pin, GPIO_PIN_RESET);
    }
}
```

如果这里上下拉高低电平写反，会导致按住key1熄灭，松开仍是亮的；按住和松开key2没反应

|            | 上拉 (Pull-Up)       | 下拉 (Pull-Down)     |
| ---------- | -------------------- | -------------------- |
| 电阻接在哪 | 引脚 ↔ **VDD**       | 引脚 ↔ **GND**       |
| 空闲时电平 | **高** (1)           | **低** (0)           |
| 按键该接哪 | 另一端接 **GND**     | 另一端接 **VDD**     |
| 按下时电平 | 低 (0)，"低电平有效" | 高 (1)，"高电平有效" |

#### 2.按键一定要写全if-else

```c
if (HAL_GPIO_ReadPin(GPIOB, KEY_Pin) == GPIO_PIN_RESET)   // 按下
    HAL_GPIO_WritePin(GPIOA, Buzzer_Pin, GPIO_PIN_RESET);  // 低电平触发 → 响
else
    HAL_GPIO_WritePin(GPIOA, Buzzer_Pin, GPIO_PIN_SET);    // 停
```

如果不写else蜂鸣器就会一直响

#### 3.热敏传感器

**DO（数字输出）**：LM393 比较器输出，只有高低电平（电位器）：只调 DO 的触发门槛，**不影响 AO**）

温度超过电位器设定阈值 → DO = 低电平

温度低于阈值 → DO = 高电平

**AO（模拟输出）**：连续电压，接 STM32 **ADC 模拟输入引脚*

![image-20261107195553066](stm32c8t6学习.assets/image-20261107195553066-179405255620815.png)

#### 4.对射式红外传感器（和热敏一个道理）

常态下，反射式传感器指示灯常亮

被挡住——高电平

无遮挡物——低电平

#### 5.反射传感器

警戒距离外——高电平

达到警戒距离——低电平

注意：上面这几种传感器配置输入模式为浮空输入

### 定时与中断

#### 1.SysTick（系统定时器）

属于 **Cortex-M 内核自带**，不是 STM32 外设，所有 M0/M3/M4 都有，F103（M3）自带，内嵌在NVIC中，系统时钟 72MHz 时，一个计数脉冲周期：
$$
(T_{tick}=\frac{1}{72000000}\ \text{s} ≈ 0.01389\ \mu\text{s}
$$
举例子（72MHz，1ms 中断一次，就是 HAL 默认时基） 需要计数次数：

72000000*0.001=72000

**工作逻辑**：载入重装载值，不断减 1；减到 0 触发中断，自动重载数值循环计数。

重载值：重载值 = SystemCoreClock / 1000

8M：重载值 = 8000；72M：重载值 = 72000

SysTick 是 24 位，重载值最大不能超过 `0xFFFFFF`。

HAL库 默认用 SysTick 做 `HAL_Delay()`！`HAL_Delay()` 的底层就是 SysTick，默认 1ms 中断一次。

它是**内核组件，没有外部引脚**，不能输出 PWM；想要 PWM 要用 TIM 定时器

前面 HAL 的`HAL_InitTick`已经把 SysTick 配置成：每隔 1ms 触发一次中断，跑进`SysTick_Handler`。

```c
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */
  static uint16_t count = 0;// 定义静态变量 count，用于在每次中断中累计次数（不随函数退出清零）
  count++; // 每进一次中断（1ms），count加1
  if(count >= 500)// 如果累计达到500次（即500ms）
  {
      count = 0;      // 清零count，重新开始计数
      HAL_GPIO_TogglePin(GPIOA , LED_R_Pin|LED_G_Pin|LED_B_Pin);// 翻转LED状态，实现闪烁效果
  }
  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
}
//main函数里没有一行代码，以上代码都写在stm32f1xx_it.c
```

#### 2.NVIC(Nested Vectored Interrupt Controller)嵌套向量中断控制器

用于**中断嵌套、优先级管理**，高优先级中断可以打断正在执行的低优先级中断。

注意：

①count必须设置为static 静态局部变量：只在第一次进入函数初始化一次，函数退出时变量保留、值不丢失，才能持续累加。

②写入板子后必须要按复位键（如果下面这个没勾选）

![image-20261107215415523](stm32c8t6学习.assets/image-20261107215415523-179405966078317.png)

#### 3.EXTI(External interpret)外部中断

**检测 GPIO 电平边沿，到边沿就触发中断**，不用主循环一直轮询（**CPU 不停循环读取引脚状态，主动去问 “按键有没有按下”**，就是轮询）读按键。

低变高：上升沿/高变低：下降沿 就输出信号，可以送到 NVIC，触发中断。

优先级：

| 优先级分组 | 抢占优先级 | 响应优先级 | 高四位描述                               |
| ---------- | ---------- | ---------- | ---------------------------------------- |
| 0          | 0 级       | 0～15 级   | 0bit 用于抢占优先级，4bit 用于响应优先级 |
| 1          | 0～1 级    | 0～7 级    | 1bit 用于抢占优先级，3bit 用于响应优先级 |
| 2          | 0～3 级    | 0～3 级    | 2bit 用于抢占优先级，2bit 用于响应优先级 |
| 3          | 0～7 级    | 0～1 级    | 3bit 用于抢占优先级，1bit 用于响应优先级 |
| 4          | 0～15 级   | 0 级       | 4bit 用于抢占优先级，0bit 用于响应优先级 |

流程：事件（按键边沿） → 外设 (EXTI) 检测 → 发请求给 NVIC → NVIC 仲裁优先级 → CPU 保存现场 → 执行中断函数 → 恢复现场 → 返回主程序

![image-20261107221452447](stm32c8t6学习.assets/image-20261107221452447-179406089540519.png)

我们一般通过编写在stm32f1xx_it.c中的回调函数Callback来实现中断

按键边沿 → 进 `EXTIx_IRQHandler`（CubeMX 自动生成的中断入口） → HAL 库里面先清中断标志、做判断 → **自动调用 `HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)`**

Pull-up（上拉） + Falling edge（下降沿） → 按键另一端 **接 GND**

Pull-down（下拉） + Rising edge（上升沿） → 按键另一端 **接 3.3V 正极**

#### 串口通讯

串口通讯（Serial Communication）：属于串行（一位一位依次传数据）通讯，简单易用，多用于设备调试输出信息。

通讯协议可以分成：

- **物理层**：规定硬件、电气特性，负责原始数据在介质上传输（类比：交流的方式，嘴巴 / 肢体）

![image-20261108200431720](stm32c8t6学习.assets/image-20261108200431720-17941394738511.png)

- **协议层**：规定通信逻辑，统一数据打包、解包规则（类比：交流的语言，中文 / 英文）

![image-20261108200754714](stm32c8t6学习.assets/image-20261108200754714-17941396767173.png)

1. 数据流向：发送设备通过 **TXD（发送引脚）** 输出数据包，送到接收设备的 **RXD（接收引脚）**，实现单方向数据传输；双向通讯需要交叉连接 TXD、RXD。
2. 协议层作用：约定数据包的帧格式，**收发双方配置必须完全相同**，否则无法正常解析数据。
3. 由于串口是异步通信，所以必须设置约束数据包格式
   1. 奇校验位：【数据位 + 校验位】里面，**1 的总个数是奇数** ；偶校验位:【数据位 + 校验位】里面，**1 的总个数是偶数**
   2. **数据位**：真正要传输的有效内容，长度可配置（5～9bit，工程最常用 8bit）

#### 1.USART(Universal Synchronous/Asynchronous Receiver/Transmitter)

通用同步异步收发器,STM32 片上外设，就是我们平时说的串口，**同时支持异步、同步两种模式**；我们调试打印用的是它的**异步模式（UART 模式）**

- **UART**：Universal Asynchronous Receiver/Transmitter，**只支持异步通信**，无时钟引脚 SCLK。

  - 引脚只用 **TX（发送）、RX（接收）**，不需要 SCLK 时钟线
    - 没有共享时钟线，收发双方**提前约定波特率、数据位、校验位、停止位**
    - 依靠**起始位下降沿**来同步采样
    - 帧结构就是你前面学的：起始位 (0) → 数据位 → 校验位 (可选) → 停止位 (1，0.5/1/1.5/2 bit 时间)
    - 优点：接线少；缺点：波特率不能偏差太大，否则乱码

- **USART** = UART 功能 + 同步通信能力，多出一根 **SCLK 时钟引脚**。

  - 三根线：TX、RX、SCLK（主机输出时钟）
    - 主机输出 SCLK 时钟信号，接收方跟着时钟边沿采样数据
    - 不需要靠起始位同步，时钟决定什么时候采样 bit
    - 传输速率更高、抗时钟误差更强；多用于智能卡、红外、LIN 等专用外设，普通调试不用
    - 可以配置时钟极性 CPOL、时钟相位 CPHA（和 SPI 类似）

  异步模式核心参数（收发必须完全一致）

  1. 波特率：9600、115200 最常用，决定每一位的传输时间
  2. 数据位：5~9bit，一般 8bit（一字节）
  3. 校验：无校验 / 奇校验 / 偶校验
  4. 停止位：0.5 / 1 / 1.5 / 2 bit（1 位最常用）

![image-20261108205928841](stm32c8t6学习.assets/image-20261108205928841-17941427703125.png)

transmi函数形参要求 `uint8_t *`，所以必须强转再取地址

1. **USER CODE BEGIN Includes**：#include 头文件
2. **USER CODE BEGIN PV**：全局变量、数组
3. **USER CODE BEGIN PFP**：函数声明
4. **USER CODE BEGIN 0**：自定义函数
5. **USER CODE BEGIN 2**：上电初始化代码（while 前）
6. **USER CODE BEGIN WHILE**：主循环业务
7. **USER CODE BEGIN 4**：中断回调函数（EXTI、UART、回调都放这！）

用printf函数

1.导库

#include "stdio.h"

#include "string.h"

2.重写函数

```c
int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
	return ch;
}
```

#### 2.串口接收模式

| 方式              | 核心行为                                          | 特点                                   | HAL 函数               |
| ----------------- | ------------------------------------------------- | -------------------------------------- | ---------------------- |
| 阻塞接收          | 调用后原地等待，收满 / 超时才返回，CPU 停在这一行 | 简单，但是会卡主程序，实时性差         | `HAL_UART_Receive`     |
| 中断接收 (非阻塞) | 调用直接返回，程序继续跑；收到数据触发中断来通知  | 不阻塞主循环，实时性较好，要写中断回调 | `HAL_UART_Receive_IT`  |
| DMA 接收 (非阻塞) | 硬件自动搬数据，几乎不占用 CPU                    | CPU 负担最小，适合大量连续数据         | `HAL_UART_Receive_DMA` |

1.阻塞

```c
	uint8_t recvBuf[2];
		printf("\r\n当前处于阻塞接收状态，等待两个字节发送\r\n");
		// 阻塞接收2个字节，如果没收到，程序会一直停在这里等待
		HAL_UART_Receive(&huart1,recvBuf,2,HAL_MAX_DELAY);
		// 回显接收到的两个字节
		HAL_UART_Transmit(&huart1,recvBuf,2,HAL_MAX_DELAY);
```

2.中断

和外部中断一样，我们通过编写回调函数实现中断

```c
/**
  * @brief  Rx Transfer completed callbacks.
  * @param  huart  Pointer to a UART_HandleTypeDef structure that contains
  *                the configuration information for the specified UART module.
  * @retval None
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{

}
```

例子：

```c
  /* USER CODE BEGIN 2 */
	HAL_UART_Receive_IT(&huart1,RxBuff,LENGTH);//使能接收中断
	printf("\r\n当前已开启接收中断，等待数据发送\r\n");
  /* USER CODE END 2 */
  void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance==USART1){//判断发生接收中断的串口
		printf("\r\n已经接收到数据，数据如下\r\n");
		HAL_UART_Transmit_IT(&huart1,RxBuff,LENGTH);//回显发送的数据
		HAL_UART_Receive_IT(&huart1,RxBuff,LENGTH);//再次使能接收中断，使得每发送5个字节都能进入中断，并且回显

	}
}
/* USER CODE END 4 */
```

点亮LED：

```c
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance==USART1){
			  RxCount++;//接收计数器每次只收 1 个字节就进一次中断
        if(RxCount==2&&strncmp((char*)RxBuff,"ON",2)==0){
            printf("已开启LED\n");
            HAL_GPIO_WritePin(GPIOA, LED_R_Pin|LED_G_Pin|LED_B_Pin, GPIO_PIN_SET);
            RxCount=0;
            memset(RxBuff,0,sizeof(RxBuff));
        }
        else if(RxCount==3&&strncmp((char*)RxBuff,"OFF",3)==0){
            printf("已关闭LED\n");
            HAL_GPIO_WritePin(GPIOA, LED_R_Pin|LED_G_Pin|LED_B_Pin, GPIO_PIN_RESET);
            RxCount=0;
            memset(RxBuff,0,sizeof(RxBuff));
        }
    }
    HAL_UART_Receive_IT(&huart1,&RxBuff[RxCount],1);
}
```

1.   单字节接收中断`HAL_UART_Receive_IT(&huart1,&RxBuff[RxCount],1);`,第二个从参数写的是当前缓冲数组的地址
2. 代码部分，if和else if必须要匹配，连写两个if会报错
3. strncmp`==0`：**前 n 个**字符完全一样，`<0`：str1 小于 str2；`>0`：str1 大于 str2
4. memset：把一块内存，连续 n 个字节，全部填充成数值 c
5. 缺陷：如果按照我当前代码输入超过 3 个字符，数组越界，缓存、计数、甚至中断环境都被破坏 → **控制直接失效**，必须复位开发板才能恢复。

处理不定长数据：

`HAL_UARTEx_ReceiveToIdle_IT()` 实现接收任意长度数据，自动判断接收完成（通过 UART **空闲中断**） 避免循环接收单字节 + 自己判断结束，代码更简洁 接收到数据后，在回调函数 `HAL_UARTEx_RxEventCallback()` 中处理 通常配合环形缓冲区、消息帧处理使用

```c
/**
  * @brief  Reception Event Callback (Rx event notification called after use of advanced reception service).
  * @param  huart UART handle
  * @param  Size  Number of data available in application reception buffer (indicates a position in
  *               reception buffer until which, data are available)
  * @retval None
  */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{

}
```

```c
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart->Instance==USART1){
		printf("已经接收到不定长数据，如下：\r");
		
		HAL_UART_Transmit_IT(&huart1,RxBuff,Size);//回显，SIZE是接收到当前字符串长度
		HAL_UARTEx_ReceiveToIdle_IT(&huart1,RxBuff,LENGTH);//再次使能中断，但注意填的还是最大长度
	}
}
```

串口间通信

```c
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart->Instance==USART1){
		USART_SendString(&huart1,"[USART1]接收到数据，正在转发到[USART2]\r\n");
		HAL_UART_Transmit_IT(&huart2,RxBuff1,Size);//回显数组1数据，SIZE是接收到当前字符串长度
		USART_SendString(&huart1,"[USART1]转发完成\r\n");
		HAL_UARTEx_ReceiveToIdle_IT(&huart1,RxBuff1,LENGTH);//再次使能中断，但注意填的还是最大长度
	}else if(huart->Instance==USART2){
		USART_SendString(&huart2,"[USART2]接收到数据，正在转发到[USART1]\r\n");
		HAL_UART_Transmit_IT(&huart1,RxBuff2,Size);//回显数组2数据，SIZE是接收到当前字符串长度
		USART_SendString(&huart2,"[USART2]转发完成\r\n");
		HAL_UARTEx_ReceiveToIdle_IT(&huart2,RxBuff2,LENGTH);//再次使能中断，但注意填的还是最大长度
	}
}

void USART_SendString(UART_HandleTypeDef *huart,char* str)
{
	//printf 默认绑定单一串口（一般只重定向到 huart1），要是用两个串口，要重写两个函数，我们干脆整合
	while(*str){
		HAL_UART_Transmit(huart,(uint8_t*)str,1,HAL_MAX_DELAY);
		str++;
	}
}
```

注意：自己写的打印函数不同于重写的fputc，要重新声明在pfp里

#### 3.DMA（Direct Memory Access）直接存储器访问

不用 CPU 搬运数据，硬件自己搬内存 <-> 外设（串口、ADC、SPI 等），不用CPU的参与，CPU 可以去干别的事情

如：外设 ↔ 存储器 ，存储器 ↔ 存储器 ，外设 ↔ 外设

1. 工作原理
   1. **预先配置参数** 配置 4 项：源地址(数据从哪来)、目标地址(数据到哪去)、传输长度(多少字节/半字/一字)、传输模式（单次 / 循环） 
   2. **启动 DMA** 启动之后，**数据搬运全程由 DMA 硬件接管** CPU 此时可以运行别的代码，不会因为搬运数据被频繁打断
   3. **传输完成通知 CPU** 数据搬完后，DMA 触发中断通知 CPU, HAL 库串口 DMA 接收完成回调：`HAL_UART_RxCpltCallback`
2. 配置

![image-20261110222351538](stm32c8t6学习.assets/image-20261110222351538-17943206344511.png)

**Increment Address 地址自增**

- Peripheral（外设地址）：**一定不要勾**，串口数据寄存器只有一个固定地址，不需要移动。
- Memory（内存地址）：**必须勾选**，不然所有收到的数据全部覆盖写到数组第 0 号位置，永远只有第一个字节。

```c
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart->Instance==USART1){
		printf("\r\n已经接收到DMA不定长数据，长度为%d，如下：",Size);
		
		HAL_UART_Transmit_DMA(&huart1,RxBuff,Size);//回显DMA，SIZE是接收到当前字符串长度
		HAL_UARTEx_ReceiveToIdle_DMA(&huart1,RxBuff,LENGTH);//再次使能中断，但注意填的还是最大长度
	}
}
```

### ADC（Analog-to-Digital Converter）

模数转换器，把电压转成单片机认识的数字，**逐次逼近型 SAR**（F103 C8T6 是 12 位 ADC）

12 位：范围 `0 ~ 4095` 

公式：**电压 = ADC 值 / 4095 × VREF** C8T6 参考电压 VREF=3.3V 

例：读到 2048 → 2048/4095×3.3 ≈ 1.65V

| 通道编号 | 通道名称  | 对应引脚 | 可用模块    | 用途              |
| -------- | --------- | -------- | ----------- | ----------------- |
| IN0      | ADCx_IN0  | PA0      | ADC1 / ADC2 | 模拟输入          |
| IN1      | ADCx_IN1  | PA1      | ADC1 / ADC2 | 模拟输入          |
| IN2      | ADCx_IN2  | PA2      | ADC1 / ADC2 | 模拟输入          |
| IN3      | ADCx_IN3  | PA3      | ADC1 / ADC2 | 模拟输入          |
| IN4      | ADCx_IN4  | PA4      | ADC1 / ADC2 | 模拟输入          |
| IN5      | ADCx_IN5  | PA5      | ADC1 / ADC2 | 模拟输入          |
| IN6      | ADCx_IN6  | PA6      | ADC1 / ADC2 | 模拟输入          |
| IN7      | ADCx_IN7  | PA7      | ADC1 / ADC2 | 模拟输入          |
| IN8      | ADCx_IN8  | PB0      | ADC1 / ADC2 | 模拟输入          |
| IN9      | ADCx_IN9  | PB1      | ADC1 / ADC2 | 模拟输入          |
| IN16     | ADCx_IN16 | 内部     | ADC1        | 内部温度传感器    |
| IN17     | ADCx_IN17 | 内部     | ADC1        | 内部参考电压 Vref |

```c
hadc1.Instance = ADC1;
hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;        // 关闭扫描模式：只单通道
hadc1.Init.ContinuousConvMode = DISABLE;           // 关闭连续转换：转一次就停
hadc1.Init.DiscontinuousConvMode = DISABLE;        // 关闭间断模式
hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;  // 软件触发，不是定时器/外部引脚触发
hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;        // 数据右对齐（常用）
hadc1.Init.NbrOfConversion = 1;                    // 转换序列长度=1
```

开始前，需要对其进行校准，**抵消 ADC 内部硬件本身自带的偏移误差，让采样值更准**。

```c
	HAL_ADCEx_Calibration_Start(&hadc1);//启动ADC校准
```

#### 1.单通道：

```c
  while (1)
  {
		HAL_ADC_Start(&hadc1);//启动一次ADC转换
		if(HAL_ADC_PollForConversion(&hadc1,50)==HAL_OK){// 使用阻塞函数，等待转换完成，超时50ms
			adc_val=HAL_ADC_GetValue(&hadc1);
			voltage=(float)adc_val/4095*3.3f;
			printf("\r\nADC原始值：%d,转换后的电压：%.3f V\r\n",adc_val,voltage);

		}
		HAL_Delay(500);
```

#### 2.多通道采集（轮询）：

![image-20261116184049561](stm32c8t6学习.assets/image-20261116184049561-17948256524071.png)

扫描模式开启：多通道序列采集，间断模式（不连续采集）开启，间断模式一次只转换序列里**1 个通道**

```c
while (1)
  {
		//每次读取三个数值
		for(int i=0;i<3;++i){
			HAL_ADC_Start(&hadc1);//每次读取都要启动adc转换
			if(HAL_ADC_PollForConversion(&hadc1,50)==HAL_OK){
				adc_val[i]=HAL_ADC_GetValue(&hadc1);
				voltage[i]=(float)adc_val[i]/4095*3.3f;
			}
		}
		printf("\r\n光敏：%.3f V,红外：%.3f V,热敏：%.3f V\r\n",voltage[0],voltage[1],voltage[2]);
		HAL_Delay(500);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
```

#### 3.多通道采集（中断+注入）：

**注入组是 ADC 里面一套高优先级的 “插队采集任务”**。

比如：你正在排队做 3 个普通 ADC 采集（规则组，光敏、红外、热敏），正常一步步转换。 这时来了一个**注入触发信号** → ADC 立刻停下手里正在做的规则转换，优先跑完注入组的通道；等注入全部采完，再回去继续刚才被打断的规则采集。 👉 相当于**硬件级插队**。

| 对比项       | 规则通道 Regular                                    | 注入通道 Injected                                            |
| ------------ | --------------------------------------------------- | ------------------------------------------------------------ |
| 优先级       | 低，正常顺序执行                                    | 高 ✅，**可以打断正在进行的规则转换**                         |
| 最大通道数量 | 最多 16 路                                          | 最多 4 路                                                    |
| 结果寄存器   | 只有 1 个 DR 寄存器扫描模式下不及时读会被新数据覆盖 | JDR1~JDR4 四个独立寄存器，互不覆盖                           |
| DMA 支持     | ✅ 支持 DMA 搬运（最常用）                           | ❌ F1 不支持 DMA                                              |
| 结束标志     | EOC（规则转换完成）                                 | JEOC（注入转换完成）                                         |
| HAL 开启函数 | `HAL_ADC_Start()` / `HAL_ADC_Start_IT()`            | `HAL_ADCEx_InjectedStart()` / `HAL_ADCEx_InjectedStart_IT()` |
| 回调函数     | `HAL_ADC_ConvCpltCallback()`                        | `HAL_ADCEx_InjectedConvCpltCallback()`                       |
| 典型用途     | 常规持续采集：光敏、红外、热敏这类传感器            | 紧急瞬态信号、故障保护、峰值捕捉                             |
| 序列寄存器   | SQR（规则序列）                                     | JSQR（注入序列）                                             |

回调函数的书写：

```c
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){//规则通道
	if(hadc->Instance==ADC1){
		adc_val[0]=HAL_ADC_GetValue(&hadc1);
	
	}
}
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef* hadc){//注入通道
	if(hadc->Instance==ADC1){
		adc_val[1]=HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);
		//第二个参数：注入序列的通道序号（Rank）
	}
}
```

主函数的调用：

```c
		HAL_ADC_Start_IT(&hadc1);//启用一次中断读取规则通道adc
		HAL_ADCEx_InjectedStart_IT(&hadc1);//启用一次中断读取注入通道adc
```

#### 4.DMA读取：

不用 DMA（你刚才写的中断方式） ADC 转换完成 → 触发中断 → CPU 跳进中断函数 → CPU 执行`HAL_ADC_GetValue()`把数据读出来存数组。 👉 每一次转换都要打断 CPU 干活，通道越多、采样越快，CPU 负担越重。

DMA：硬件自动把 ADC 结果搬到内存数组，全程不用 CPU 介入，解放 CPU，适合多通道连续采集。

配置DMA时，**Memory Increment Address（内存地址自增）：勾选 ✅** 数据搬到内存数组 `adc_buf[]`，搬完第一个，地址 + 1，存到下一个数组元素，实现依次存入 `buf[0],buf[1],buf[2]...`。关掉的话所有数据全部覆盖写到 `buf[0]`。

F1 系列 ADC 的 DMA 只能配合规则组（Regular Group），注入组（Injected Group）不支持 DMA。

故使用HAL_ADC_Start_DMA(hadc, pData, Length)和void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)

```c
		//启动adc+dma
		HAL_ADC_Start_DMA(&hadc1,(uint32_t*) adc_val,2);
		HAL_Delay(500);
```

```c
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){
	if(hadc->Instance==ADC1){
		voltage[0]=(float)adc_val[0]/4095*3.3f;
		voltage[1]=(float)adc_val[1]/4095*3.3f;
		printf("\r\n光敏：%.3f V,红外:%.3f V\r\n",voltage[0],voltage[1]);
	}
}
```

回调函数名字和规则通道读取中断是同一个 `HAL_ADC_ConvCpltCallback`，但是触发逻辑完全不一样！

| 方式         | 启动函数            | 回调触发时机                                |
| ------------ | ------------------- | ------------------------------------------- |
| ADC 中断 IT  | `HAL_ADC_Start_IT`  | 单个通道转换结束就进回调                    |
| ADC+DMA 扫描 | `HAL_ADC_Start_DMA` | **一整组全部通道采集 + 搬运完成后**才进回调 |



### TIM定时器

TIM = Timer，定时器，属于片上外设，独立于内核运行，可以产生精准时序信号，**不需要 CPU 一直阻塞等待**。 DWT 是 Cortex 内核里的调试计数器，只适合做延时；TIM 是外设定时器，支持中断、PWM、输入捕获、触发 DMA/ADC。

分类

| 类型       | 定时器                 | 能力                                            | 典型用途                   |
| ---------- | ---------------------- | ----------------------------------------------- | -------------------------- |
| 高级定时器 | TIM1、TIM8             | 互补 PWM、死区、刹车、重复计数器                | 电机驱动、大功率 H 桥      |
| 通用定时器 | TIM2、TIM3、TIM4、TIM5 | PWM、输入捕获、输出比较、定时中断、触发 DMA/ADC | LED 调光、编码器、周期采样 |
| 基本定时器 | TIM6、TIM7             | 仅定时更新中断，无外部通道                      | 简单周期任务               |



1. **CNT**：计数器，向上计数模式：从 0 开始递增
2. **PSC**：预分频器，对定时器时钟分频，`PSC = 分频系数 - 1`
3. **ARR**：自动重装载值，CNT 计数到 ARR，产生更新事件，CNT 清零
4. **CCR**：捕获比较寄存器，PWM / 输入捕获专用（只有通用 / 高级定时器才有）

 $$T_{update} = \frac{(PSC+1)\times(ARR+1)}{f_{TIMCLK}}$$ 

- $T_{update}$：溢出周期（秒） 
- $f_{TIMCLK}$：定时器输入时钟频率（F1，APB1分频≠1时，TIM2~TIM4时钟=72MHz）
-  频率：$f = \dfrac{1}{T_{update}}$

auto-reload preload 自动重装载预装载 > 定时器有两层寄存器：**影子寄存器（硬件实际工作） + 预装载寄存器（软件写入）** 

- Enable：预装载开启。修改ARR，新值缓存，**等更新事件才更新影子寄存器**，同步更新，波形稳定，PWM推荐开启。 - Disable：预装载关闭。修改ARR**直接写入影子寄存器，立即生效**，定时中断调试常用。

TIM控制闪烁频率：

```c
		if(HAL_GPIO_ReadPin(GPIOB,KEY1_Pin)==GPIO_PIN_RESET)//上拉——低电平为按下
		{
			//每次按下切换，将arr在1000-1和10000-1间切换
			model=!model;
			HAL_TIM_Base_Stop(&htim2);//先关闭，再调参
			__HAL_TIM_SET_AUTORELOAD(&htim2,tim_arr[model]);//设置ARR
			__HAL_TIM_SET_COUNTER(&htim2,0);//清零计数CNT
			HAL_TIM_Base_Start(&htim2);//重启定时器
			
			while(HAL_GPIO_ReadPin(GPIOB,KEY1_Pin)==GPIO_PIN_RESET);//消抖，如果按住就停在这
		}
```

```c
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
		if(htim->Instance==TIM2){//判断是否为TIM2的中断
		HAL_GPIO_TogglePin(GPIOA,LED_R_Pin|LED_Y_Pin|LED_B_Pin);
		}
}
```

高级定时器：

RCR = 0：每溢出一次，立刻产生更新事件；等同于通用定时器

RCR = N：计数器每溢出 1 次，RCR 自动减 1；**直到 RCR 减到 0，才产生一次更新中断 / 更新事件**

#### 1.PWM**（Pulse Width Modulation）脉宽调制**

通过控制一个周期内**高电平持续时间（占空比）**，用高速方波模拟出连续等效电压的技术。

应用场景：LED 呼吸灯、电机调速、舵机控制、DAC 模拟输出。

**三个核心寄存器：PSC、ARR、CCR**

① PSC 预分频寄存器 Prescaler 

- 作用：对定时器输入时钟分频，控制计数器 CNT 的自增速度 

- 规则：寄存器写 N，实际分频系数是 PSC+1

-  公式： $$f_{cnt}=\frac{f_{tim}}{PSC+1}$$ 

- ftim：定时器内核时钟（F1：APB2定时器72MHz，APB1定时器36MHz） fcnt：计数器计数频率（CNT多久+1） 

   例：ftim=72MHz, PSC=71 , fcnt=72000000/(71+1)=1MHz，CNT 每1μs +1

②ARR 自动重装载寄存器 Auto-Reload Register 

- 作用：CNT计数上限，决定**PWM载波频率、周期、调光分辨率** - 

- 规则：CNT从0向上计数，加到ARR → 计数器清零，产生更新事件，完成一个PWM周期 

- 公式： $$f_{pwm}=\frac{f_{tim}}{(PSC+1)(ARR+1)}$$ $$T_{pwm}=\frac{1}{f_{pwm}}=(PSC+1)(ARR+1)\cdot\frac{1}{f_{tim}}$$ 

-  ARR越大：PWM频率越低；同时调光档位越多，亮度调节越细腻, ⚠️ 呼吸灯工程中，ARR**一般固定不变**，保证载波频率稳定不频闪

③CCR 捕获比较寄存器 Capture/Compare Register -

- 作用：比较阈值，决定一个PWM周期内**高电平持续时长 → 占空比** 

- 占空比公式（PWM模式1，向上计数）： $$Duty=\frac{CCR}{ARR+1}\times100\%$$ 

##### 1.SG90：

周期 20ms，高电平 0.5~2.5ms，0~180 度，5V 供电。

我们选 PSC = 71，计数频率 = 72000000 ÷ 72 = 1000000 Hz，也就是 1MHz，计数器每走 1 次 = **1 μs（微秒）**

一个 PWM 周期一共需要多少个计数 20ms = 20 × 1000 = 20000 μs，每 1μs 计一次数，所以一共要计 20000 次 ARR + 1 = 20000 ARR = 20000 - 1 = **19999**

算 CCR（高电平时间） SG90 要求高电平：0.5ms ~ 2.5ms 

$$CCR = \frac{t_{high}}{T_{pwm}} \times (ARR+1)$$

示例： $t_{high}=0.5\mathrm{ms}$ $$CCR=\frac{0.5}{20}\times20000 = 500$$

以此类推，1.5ms->1500,2.5ms->2500

**如果接线好后，舵机嗡嗡叫，应该是隔离器导致电压小，外接电源就行了，但注意，舵机和开发板要共地**

```c
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3);//启动TIM3的通道3的PWM——PB0
	
	//初始化舵机角度-90°
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,sg90_angle);
```

```c
		if(HAL_GPIO_ReadPin(GPIOB,KEY1_Pin)==RESET){
			if(sg90_angle+SG90_STEP<=SG90_MAX)//如果加上后没有超过最大角度就加
			sg90_angle+=SG90_STEP;
			
			__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,sg90_angle);
			HAL_Delay(300);
			while(HAL_GPIO_ReadPin(GPIOB,KEY1_Pin)==RESET);
			
		}
		if(HAL_GPIO_ReadPin(GPIOB,KEY2_Pin)==RESET){
		if(sg90_angle-SG90_STEP>=SG90_MIN)//如果减去后没有超过最小角度就减
			sg90_angle-=SG90_STEP;
			
			__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,sg90_angle);
			HAL_Delay(300);
			while(HAL_GPIO_ReadPin(GPIOB,KEY2_Pin)==RESET);
		}
```

##### 2.呼吸灯

1）PWM 载波周期（CubeMX，固定不变）

就是 PWM 方波本身的频率，你呼吸灯设置的 1kHz，周期 1ms。 由 `PSC` 和 `ARR` 决定：

$$T_{PWM}=\frac{(PSC+1)(ARR+1)}{f_{timer}}$$   

$$f_{PWM}=\frac{f_{timer}}{(PSC+1)(ARR+1)}$$

 作用：防止 LED 肉眼频闪，**这个不要拿来调呼吸快慢！**

2）呼吸变化周期（代码里控制，你要调的这个）

指：**最亮 → 最暗 → 最亮，完整呼吸一圈花多久** 你的档位范围：`0 ~ 999`，一共 1000 级亮度

```c
ccr_val += step;
HAL_Delay(1);  // 每改一次亮度，等待多久
```

```c
  /* USER CODE BEGIN 2 */
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_3);
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_4);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_2,pwm_val);
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3,pwm_val);
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_4,pwm_val);
		
		pwm_val += dir;
		if(pwm_val>=999) dir=-10;
		if(pwm_val<=0) dir=10;
		
		HAL_Delay(10);//1000/10=100.100次一次亮——暗，10ms*100=1s
```

#### 2.用TIM触发ADC采集

TRGO：定时器主模式触发输出信号，是芯片内部信号，不引出到 IO 引脚，用来同步触发其他外设（ADC、DAC、别的定时器）

我们通过arr上溢/下溢产生一个TRGO信号控制ADC转换

$$ V_{sense}=\frac{adc_{raw}}{4095}\times3.3 $$ $$ T(^\circ C)=\frac{1.43-V_{sense}}{0.0043}+25 $$

![image-20261117235356746](stm32c8t6学习.assets/image-20261117235356746-17949308413301.png)

```c
	HAL_ADCEx_Calibration_Start(&hadc1);//启动ADC1校准
	HAL_ADC_Start(&hadc1);//启动ADC1转换
	HAL_TIM_Base_Start(&htim3);//启动基础定时器（非中断）
	HAL_Delay(3000);//预热，刚开始不稳定
```

```c
		 if(HAL_ADC_PollForConversion(&hadc1,HAL_MAX_DELAY)==HAL_OK)
		 {
				adc_val=HAL_ADC_GetValue(&hadc1);
			 voltage=(float)adc_val/4095*3.3f;
			 tem=(1.43f-voltage)/0.0043+25;
			 printf("\r\n当前芯片内部温度：%.3f°C\r\n",tem);
			 //不用写延时，因为这里是等待定时器触发完成，否则不会通过
		 }
```

我们设置**PSC=7200-1，ARR=5000-1**，那么 **TRGO 每 500ms 发一次，也就是 ADC 采集间隔 500ms**。

#### 3.输入捕获

定时器检测外部引脚电平边沿（上升 / 下降），**硬件自动把当前 CNT 计数器的值锁存进 CCRx**，用来测外部信号的**周期、频率、高电平脉宽、占空比**。

旋转编码器

输出 A、B 两相，相位差 90°；部分带 Z 相（零位，转一圈一个脉冲）

![image](stm32c8t6学习.assets/560b3edf4d42b104a64ac93522812467tplv-be4g95zd3a-448x448.jpeg)

| 模式                | 说明                        | 一圈总计数 |
| ------------------- | --------------------------- | ---------- |
| X1（TI1）           | 只在 A 相上升沿计数         | 1×PPR      |
| X2（TI1 or TI2）    | A 相上升 + 下降沿计数       | 2×PPR      |
| X4（TI1+TI2，推荐） | A、B 全部上升、下降沿都计数 | 4×PPR      |

> PPR：每转一圈，A 相输出的脉冲个数（比如 100PPR，A 相一圈 100 个方波）

编码器模式下：**定时器 PSC 预分频无效！** 计数时钟由 AB 边沿驱动，不是 72M 内部时钟，定时器配置定时器通道：`Encoder Mode`

相关定义：

```c
int16_t encoder_cnt=0;//编码器当前计数值
int16_t encoder_last=0;//上次编码器计数值
uint32_t no_move_time=0;//编码器未移动时间
uint8_t encoder_static=0;//0:运动，1：静止
```

开始前先启动定时器编码：

```c
	HAL_TIM_Encoder_Start(&htim3,TIM_CHANNEL_ALL);
```

核心代码：

```c
  while (1)
  {
		encoder_cnt=__HAL_TIM_GET_COUNTER(&htim3);
		
		if(encoder_cnt!=encoder_last)//判断是否移动
		{
			encoder_static=0;
			
			no_move_time=HAL_GetTick();//记录最后移动的时间
			int16_t diff=encoder_cnt-encoder_last;//计算走过的步数（脉冲）
			if(__HAL_TIM_IS_TIM_COUNTING_DOWN(&htim3))//判断旋转方向，向下计数记为1
			{
				printf("逆时针移动：%d,当前计数：%d\r\n",diff,encoder_cnt);
			}else
			{
				printf("顺时针移动：%d,当前计数：%d\r\n",diff,encoder_cnt);
			}	
			
			encoder_last=encoder_cnt;//更新最后位置
		}else{
			if(HAL_GetTick()-no_move_time>=2000&&encoder_static==0)//限制打印次数,防止静止后一直输出打印信息
			{
				encoder_static=1;//静止后只打印1次
				printf("当前编码器静止超过两秒，当前位置：%d\r\n",encoder_cnt);
			}
		
		}
```

#### 4.TRIG

- **TRGI（TRIG，触发输入）**：定时器**接收外部触发信号**，属于从机（Slave） 来源：别的定时器的 TRGO、ETR 引脚、ITR 内部触发线
- **TRGO（触发输出）**：定时器**向外送出触发脉冲**，属于主机（Master） 去向：送给别的定时器 TRGI、送给 ADC 做转换触发（你之前的 TIM 触发 ADC 就是这个）

在**输入捕获**里,直接捕获和间接捕获成对：CH1&CH2 一组，CH3&CH4 一组

```c
uint32_t start_time=0;//记录超声波回响开始时间
uint32_t end_time=0;//记录超声波回响结束时间

float pulse_width=0.0f;//计算出高电平脉宽时间
float distance=0.0f;//根据脉宽计算出距离值
```

```c
void CS100A_TRIG_START()
{
	HAL_GPIO_WritePin(GPIOA,CS100A_TRIG_Pin,GPIO_PIN_SET);
	
	//1个for循环8个指令周期，要达成10微秒，根据时钟频率72兆赫兹，8*9=72 -》1微秒，要90个周期
	for(uint16_t i=0;i<90;++i);
	
	HAL_GPIO_WritePin(GPIOA,CS100A_TRIG_Pin,GPIO_PIN_RESET);

}
```

```c
		//清零计数器CNT
		__HAL_TIM_SetCounter(&htim2,0);
		
		//开启输入捕获
		HAL_TIM_IC_Start(&htim2,TIM_CHANNEL_1);//捕获下降沿
		HAL_TIM_IC_Start(&htim2,TIM_CHANNEL_2);//捕获上升沿
		
		//发送超声波触发信号
		CS100A_TRIG_START();
		
		while(__HAL_TIM_GET_FLAG(&htim2,TIM_FLAG_CC2)==RESET);//没置位就一直在循环中等待
		__HAL_TIM_CLEAR_FLAG(&htim2,TIM_FLAG_CC2);//读取上升沿中断标志位
		start_time=HAL_TIM_ReadCapturedValue(&htim2,TIM_CHANNEL_2);//读取通道2捕获的上升沿时间
		
		while(__HAL_TIM_GET_FLAG(&htim2,TIM_FLAG_CC1)==RESET);//没置位就一直在循环中等待
		__HAL_TIM_CLEAR_FLAG(&htim2,TIM_FLAG_CC1);//读取下降沿中断标志位
		end_time=HAL_TIM_ReadCapturedValue(&htim2,TIM_CHANNEL_1);//读取通道1捕获的下降沿时间
		
		//读取完，停止捕获(避免干扰下次采样）
		HAL_TIM_IC_Stop(&htim2,TIM_CHANNEL_1);
		HAL_TIM_IC_Stop(&htim2,TIM_CHANNEL_2);
		
		uint32_t delta=end_time-start_time;
		pulse_width=(float)delta*1e-6f;//换算成以秒为单位的时间差
		distance=pulse_width*324.0f/2.0f;
		
		printf("当前距离：%.2f",distance);
		HAL_Delay(500);
```

#### 5.TB6612FNG 电机驱动模块

接线：

| 引脚 | 作用                                 | 野火接线                         |
| ---- | ------------------------------------ | -------------------------------- |
| PWMA | A 路 PWM 输入，控制转速              | PB0（TIM3_CH3）                  |
| AIN1 | A 路方向引脚 1                       | PA4                              |
| AIN2 | A 路方向引脚 2                       | PA5                              |
| AO1  | A 路电机输出 1                       | 电机一根线                       |
| AO2  | A 路电机输出 2                       | 电机另一根线                     |
| STBY | 待机使能，高电平工作，低电平锁死停机 | PA7                              |
| VCC  | 芯片逻辑供电（给内部信号识别电路）   | STM32 5V                         |
| VM   | 电机功率电源（动力电）               | 外接电源正极（4.5~6V）           |
| GND  | 公共地                               | 外接电源负极 + STM32 GND（共地） |

VCC ≠ VM

- VCC：给 TB6612 “大脑” 供电，和 STM32 电平匹配，接开发板 5V
- VM：电机动力电，单独外接电源，电机启动电流大，不能用 USB 5V 供电

**共地（重中之重）** 外接电源负极、TB6612-GND、STM32-GND 三点必须连通。 不共地：单片机信号没有参考电位，电机抖动、不转、乱转。

STBY 默认必须拉高，否则电机永远不动。

电机两根线不分正负极，互换两根线，转向反转，不会烧坏驱动。



方向真值表：

| AIN1 | AIN2 | 状态               |
| ---- | ---- | ------------------ |
| 1    | 0    | 正转               |
| 0    | 1    | 反转               |
| 0    | 0    | 刹车（快速制动）   |
| 1    | 1    | 禁止，不能这样配置 |

定时器时钟 72MHz，PSC=71，ARR=99 → PWM 频率 10kHz（无噪音）

先使能：

```c
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3);//开启PWM输出（PB0-TIM3-CH3)
	HAL_GPIO_WritePin(STBY_GPIO_Port,STBY_Pin,GPIO_PIN_SET);//STBY电平拉高使能
```

封装电机设置函数：

```c
void  Motor_Set(uint8_t dir,uint16_t speed)
{
		__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,speed);
		if(dir==0)//正转
		{
			HAL_GPIO_WritePin(AIN1_GPIO_Port,AIN1_Pin,GPIO_PIN_SET);//AIN1高电平
			HAL_GPIO_WritePin(AIN2_GPIO_Port,AIN2_Pin,GPIO_PIN_RESET);//AIN2低电平

		}
		else//反转
		{
			HAL_GPIO_WritePin(AIN1_GPIO_Port,AIN1_Pin,GPIO_PIN_RESET);//AIN1低电平
			HAL_GPIO_WritePin(AIN2_GPIO_Port,AIN2_Pin,GPIO_PIN_SET);//AIN2高电平
		}
}
```

相关定义：

```c
uint8_t speed_mode=0;//0慢速，1快速
uint8_t dir_mode=0;//0正向，1反向
```

```c
#define SPEED_LOW 20//低速，占空比20%
#define SPEED_HIGH 80//高速，占空比80%
```

核心代码：

```c
		if(HAL_GPIO_ReadPin(KEY1_GPIO_Port,KEY1_Pin)==RESET)//KEY1切换速度
		{
			speed_mode=!speed_mode;
			uint16_t speed=(speed_mode==0?SPEED_LOW:SPEED_HIGH);
			Motor_Set(dir_mode,speed);
			
				while(HAL_GPIO_ReadPin(KEY1_GPIO_Port,KEY1_Pin)==RESET);//等松手
		}
		if(HAL_GPIO_ReadPin(KEY2_GPIO_Port,KEY2_Pin)==RESET)//KEY2切换方向
		{
			dir_mode=!dir_mode;
			uint16_t speed=(speed_mode==0?SPEED_LOW:SPEED_HIGH);
			Motor_Set(dir_mode,speed);
			
				while(HAL_GPIO_ReadPin(KEY2_GPIO_Port,KEY2_Pin)==RESET);//等松手
		}
```

### 建立工程模板

1. 新建工程文件夹

   - Doc：文档、原理图、手册、说明
   - Libraries：STM32 固件库文件（底层库，不要随便改）

   1） Libraries\CMSIS（ARM 内核层）

   | 拷贝来源                             | 内容                                                         |
   | ------------------------------------ | ------------------------------------------------------------ |
   | CMSIS\CM3\CoreSupport                | `core_cm3.c`、`core_cm3.h`                                   |
   | CMSIS\CM3\DeviceSupport\ST\STM32F1xx | `system_stm32f1xx.c`、`stm32f1xx.h`、`system_stm32f1xx.h`    |
   | 同上 \startup\arm                    | `startup_stm32f10x_hd.s`（大容量）/ `_md.s`（中容量），**按芯片选一个** |

   2）Libraries\STM32F1xx_HAL_Driver（外设驱动层）

   | 拷贝来源 | 内容                                                         |
   | -------- | ------------------------------------------------------------ |
   | Inc      | 全部 `stm32f1xx_hal_xxx.h`（用不到的可以不拷，但 `hal_conf.h` 里要同步注释） |
   | Src      | 全部 `stm32f1xx_hal_xxx.c`                                   |

   - Project：Keil 工程文件、编译输出、hex
   - User：用户代码，main.c、中断、自己写的驱动

    1）User（应用层 + 配置 + 中断）

   | 文件                   | 作用                                       |
   | ---------------------- | ------------------------------------------ |
   | `main.c`               | 主函数入口                                 |
   | `main.h`               | 全局声明                                   |
   | `stm32f1xx_hal_conf.h` | HAL 库裁剪开关（在 HAL_Driver\Inc 拷过来） |
   | `stm32f1xx_it.c`       | 中断服务函数                               |
   | `stm32f1xx_it.h`       | 中断声明                                   |
   | `system_stm32f1xx.c`   | 系统时钟相关初始化文件                     |

   

2. **拷贝文件** 把固件库对应文件放到 Libraries、User 文件夹

3. **新建工程框架** 打开 Keil，新建工程、命名，选择对应的 STM32 芯片型号

4. **添加分组及文件** 在 Keil 里面新建 Groups（分组），往分组添加 `.c`、`.s` 启动文件

5. **魔术棒设置（Options for Target）** 核心配置：芯片、晶振、编译优化、头文件路径、输出 HEX、调试器

6. **添加 main.c 内容** 在 User 分组下编写 main.c，写主逻辑代码

| 分组名               | 放什么文件                                       | 是否必须                   |
| -------------------- | ------------------------------------------------ | -------------------------- |
| STARTUP              | startup_stm32f10x_hd.s（启动文件，按芯片容量选） | ✅ 必须                     |
| CMSIS                | system_stm32f1xx.c、core_cm3.c                   | ✅ 必须                     |
| STM32F1xx_HAL_Driver | Src 目录下所有`stm32f1xx_hal_xxx.c`              | ✅ 必须                     |
| USER                 | main.c、stm32f1xx_it.c                           | ✅ 必须                     |
| DOC                  | readme.txt                                       | ❌ 纯说明，**不用加进编译** |

![image-20261119165557681](stm32c8t6学习.assets/image-20261119165557681-17950785616971.png)

魔术棒设置：

| 选项卡      | 核心作用                 | 重点配置（野火模板）                                         |
| ----------- | ------------------------ | ------------------------------------------------------------ |
| **Target**  | 目标芯片、时钟、编译器   | 1. 选择芯片型号2. 晶振频率（HSE，一般 8M）3. 编译器：ARM Compiler V5（野火模板常用 V5） |
| **Output**  | 编译输出文件             | 1. 输出路径：`.\Project\Objects\`2. ✅ **Create HEX File**（勾选，生成 hex 用来下载） |
| **Listing** | 清单文件（汇编、符号表） | 输出路径：`.\Project\Listings\`实验可以不配，不影响程序运行  |
| **C/C++**   | 最容易报错的一页！       | 1. **宏定义**：`USE_HAL_DRIVER,STM32F103xB`（根据你的芯片容量改）2. ✅ C99 Mode 开启3. 优化等级：`-O0`（调试用，不优化；考试实验推荐 O0）4. ✅ Include paths：添加所有头文件路径（CMSIS、HAL_Driver\Inc、USER） |
| **Debug**   | 下载调试器               | 1. 仿真器：CMSIS-DAP / J-Link / ST-Link2. 接口：SW（优先用 SW，省引脚）、JTAG3. 可勾选下载后自动复位运行 |

### DWT（Data Watchpoint and Trace）

**数据观察点与跟踪单元，属于内核调试外设** 核心寄存器：**CYCCNT（周期计数器，32 位向上计数）**

- 规则：**内核时钟每跳 1 次，CYCCNT +1**
- 72MHz 内核：1 个计数 = 1/72 μs ≈ 0.01389 μs，$T_{max} = \frac{2^{32}}{72000000} \approx \mathbf{59.6}\mathrm{s}\text{（约 60s）}$
- 用途：**高精度微秒级延时、代码运行耗时测量**（比 for 软延时准很多）
- 和 SysTick 区分
  - DWT：**CYCCNT，随内核时钟一直跑，用来测耗时、微秒延时**，属于调试组件
  - SysTick：系统滴答定时器，专门用来做毫秒延时、系统节拍，是定时器

#### 开启 CYCCNT 四步

1. `DEMCR`寄存器第 24 位置 1：使能 DWT 模块
2. 清零 `CYCCNT` 计数器
3. `DWT_CTRL`（DWT_CR）bit0 置 1：开启 CYCCNT 计数
4. 周期数 ↔ 时间换算：

$$ \text{秒} = \frac{CYCCNT}{SystemCoreClock} $$ $$ \text{ms} = \frac{CYCCNT \times 1000}{SystemCoreClock} $$ $$ \text{us} = \frac{CYCCNT \times 1000000}{SystemCoreClock} $$

```c
void DWT_Init(void)
{
    /* 使能DWT外设 */
		//|=：按位或赋值，**只把第 24 位改成 1，其余所有位保持原样不变
    DEMCR |= (uint32_t)DEMCR_TRCENA;

    /* DWT CYCCNT寄存器计数清0 */
    DWT_CYCCNT = (uint32_t)0U;

    /* 使能Cortex-M DWT CYCCNT寄存器，开始计数 */
    DWT_CTRL |= (uint32_t)DWT_CTRL_CYCCNTENA;
}
```

```c
/**
 * @brief 读取当前时间戳
 * @param 无
 * @retval 当前时间戳，即DWT_CYCCNT寄存器的值
 */
uint32_t DWT_GetTick(void)
{
    return ((uint32_t)DWT_CYCCNT);
}
/**
 * @brief 节拍数转化时间间隔(微秒单位)，算出1 个 tick 等于多少微秒
 * @param tick :需要转换的节拍数
 * @param frequency :内核时钟频率
 * @retval 时间间隔(微秒单位)
 */
uint32_t DWT_TickToMicrosecond(uint32_t tick,uint32_t frequency)
{
    return (uint32_t)(1000000.0/frequency*tick);
}
/**
 * @brief  DWT计数实现精确延时，32位计数器
 * @param  time :延迟长度，单位1 us
 * @retval 无
 * @note   无
 */
void DWT_DelayUs(uint32_t time)
{
    /* 将微秒转化为对应的时钟计数值，时钟周期/1s= */
    uint32_t tick_duration = time * (SystemCoreClock / 1000000);//整数除法，得到1 微秒有多少个时钟节拍  72000000 / 1000000 = 72
    uint32_t tick_start = DWT_GetTick();         /* 刚进入时的计数器值 */
    while(DWT_GetTick() - tick_start < tick_duration);
}
/**
 * @brief  DWT计数实现精确延时，32位计数器
 * @param  time :延迟长度，单位1 ms
 * @retval 无
 */
void DWT_DelayMs(uint32_t time)
{
    for(uint32_t i = 0; i < time; i++)
    {
        DWT_DelayUs(1000);
    }
}
```



`#ifndef` / `#define` / `#endif`这三个合起来叫 **头文件保护宏（header guard）**，属于 C 预编译指令，不是 C 代码。

- `#ifndef` = **if not defined** → 如果**没有定义过**这个宏
- `#define __BSP_DWT_H` → 那就定义这个宏
- `#endif` → 结束判断

![image-20261119211524663](stm32c8t6学习.assets/image-20261119211524663.png)

ODR 是输出寄存器，读写都可以，改引脚电平要先读出原值再改位写回去，容易和别的引脚冲突。 BSRR 是只写寄存器，低 16 位写 1 就把对应引脚拉高，高 16 位写 1 就拉低，写 0 无效，不用读原值，不会影响别的引脚，HAL 库写引脚底层就是用 BSRR。 同一个引脚置位复位同时写 1 时，复位优先级更高。

#### DHT11

单总线双向 IO，**一根数据线，主机切换输入 / 输出**；分辨率只有整数，湿度 0~99%，温度 0~50℃，便宜、时序要求严格，**必须精准 us 延时**，正好用之前的 BSP_DWT_Delay_us

一次传输 **40bit = 5 字节，高位先发**

| 字节  | 含义                       |
| ----- | -------------------------- |
| Byte0 | 湿度整数（8bit）           |
| Byte1 | 湿度小数（DHT11 固定为 0） |
| Byte2 | 温度整数（8bit）           |
| Byte3 | 温度小数（8bit）           |
| Byte4 | 校验和（8bit）             |

1. **上电稳定阶段** DHT11 上电后需要等待 **1s**，跳过不稳定期，这段时间不能发指令；空闲时数据线被上拉电阻拉到高电平。
2. **主机起始信号**

- IO 配置为**推挽输出**，把数据线拉低，**持续时间 >18ms**（通知 DHT11 准备接收）
- 之后主机把 IO 切换成**输入模式**，释放总线；依靠外部上拉电阻，数据线回到高电平
- 等待 DHT11 发出应答信号

![image-20261119232957945](stm32c8t6学习.assets/image-20261119232957945-17951022002235.png)

从机（DHT11）收到主机的起始信号之后，输出应答信号：

1. 先拉低数据线：**83us**
2. 再拉高数据线：**87us**

**这两个写反会出现很严重的问题！**

![image-20261120225317845](stm32c8t6学习.assets/image-20261120225317845-17951863992173.png)

![image-20261119233130749](stm32c8t6学习.assets/image-20261119233130749-17951022925547.png)

应答结束后，DHT11 连续发送 40bit，**每一位都是先 54us 低电平作为起始**，靠后面高电平时长区分 0 和 1：

![image-20261119233332509](stm32c8t6学习.assets/image-20261119233332509-17951024158999.png)

时序图：

![image-20261119233641126](stm32c8t6学习.assets/image-20261119233641126-179510260274911.png)

![image-20261120200429122](stm32c8t6学习.assets/image-20261120200429122-17951762736291.png)

核心代码：

```c
uint8_t DHT11_ReadByte(void)
{
	uint8_t value=0;
	
	for(uint8_t i=0;i<8;++i)
	{
		//等待信号变高，开始传输第i位数据
		while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_RESET);
		
		DWT_DelayUs(40);//延时40微秒，判断是0还是1
		//如果40微秒后仍是高电平，表示该位为1
		if(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_SET)
		{
				value |= (1 << (7 - i));  // 高位先传！DHT11 先发 bit7，再 bit6…bit0
			
				//等待信号变低，开始接收下一位
				while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_SET);	
		}
		//如果40微秒后是低电平，该位为0
	}
	return value;//重复8次，读出一组数据
}

HAL_StatusTypeDef DHT11_ReadData(DHT11_DATA_TYPEDEF* data)
{
	//超时计数器
	uint8_t retry;
	
	//1.主机拉低总线，发送起始信号(至少18ms）
	DHT11_SetGPIOMode(GPIO_MODE_OUTPUT_PP,GPIO_NOPULL);//设置为推挽输出
	HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin,GPIO_PIN_RESET);
	DWT_DelayMs(20);//拉低电平20ms，通知DHT11开始传输数据
	HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin,GPIO_PIN_SET);
	DWT_DelayUs(30);//拉高等待30微秒
	
	//2.主机设置引脚为输入模式，等待DHT11响应信号,依靠外部上拉电阻，数据线回到高电平
	DHT11_SetGPIOMode(GPIO_MODE_INPUT,GPIO_PULLUP);
	
	//3.从机（DHT11）收到主机的起始信号之后，输出应答信号：（先拉低再拉高）
	

	//处于拉低，等待拉高响应信号（最多等100us），如果还是低电平就报错
	retry=0;
	while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_RESET)
	{
		if(++retry>100)
			return HAL_ERROR;
		DWT_DelayUs(1);
	}
		//处于拉高，等待拉低响应信号（最多等100us），如果还是高电平就报错
	retry=0;
	while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_SET)
	{
		if(++retry>100)
			return HAL_ERROR;
		DWT_DelayUs(1);
	}
	
	//4.读取5字节数据（湿度整数、小数，温度整数、小数，校验和）
	data->humi_int=DHT11_ReadByte();
	data->humi_deci=DHT11_ReadByte();
	data->temp_int=DHT11_ReadByte();
	data->temp_deci=DHT11_ReadByte();
	data->check_sum=DHT11_ReadByte();
	
	//5.校验数据是否正确
	uint8_t sum=data->humi_int+data->humi_deci+data->temp_int+data->temp_deci;
	return sum==data->check_sum?HAL_OK:HAL_ERROR;
}
```



### IIC

物理层：

![image](stm32c8t6学习.assets/6248de6ce9c32b82bd932c129c06bb17tplv-be4g95zd3a-448x448.jpeg)

**同步、半双工、两线串行总线**，两根线：`SCL`时钟线(用于同步）、`SDA`数据线（收发数据）；总线空闲时两根线都为高电平，**必须外部上拉**（线与逻辑），防止悬空出现数据混乱；支持**多从机**，每个从机有**独立地址**，主机靠地址选择设备通信；支持**多主机**，通过**仲裁**避免总线冲突；I2C 三种速率：标准模式：**100 kbit/s**，快速模式：**400 kbit/s**（最常用），高速模式：3.4 Mbit/s，绝大多数器件不支持

协议层：

协议包含：**起始信号、停止信号、数据有效性、应答 ACK/NACK（从机）、仲裁、时钟同步、地址广播**

通信过程

![image-20261120235912668](stm32c8t6学习.assets/image-20261120235912668-17951903565887.png)

阴影：主机，白色：从机

写过程：主机先发送起始信号 S，接着发送 7 位从机地址和写位 0，被选中的从机返回 ACK 应答；之后主机依次发送数据字节，每发送一个字节后**从机回复 ACK**，可连续传输多组数据，全部传输完成后主机发送停止信号 P，结束本次通信。

**I2C 带重复起始 Sr 的读操作（寄存器读，考试高频）**： 主机先发送起始信号 S，发送从机地址 + 写位 0，从机应答 ACK，主机发送寄存器地址；接着发送重复起始信号 Sr，再次发送从机地址 + 读位 1，从机应答 ACK，从机输出数据，主机依次应答，读完最后一字节主机发 NACK（非应答），最后主机发送停止信号 P 结束通信。

#### 起始和停止

![image-20261121000416176](stm32c8t6学习.assets/image-20261121000416176-17951906589399.png)

起始：SDA由高电平切换为低电平

停止：SDA由低电平切换为高电平

SCL 都为高电平，，起始和停止信号一般由主机产生。

#### 数据有效性

![image-20261121000836830](stm32c8t6学习.assets/image-20261121000836830-179519091853211.png)

I2C 通过 SDA 传输数据、SCL 同步时钟；SCL 为高电平时 SDA 电平有效，高代表 1、低代表 0，SCL 为低电平时 SDA 可以切换电平、数据无效，数据按字节传输，一次传输字节数量没有限制。

#### 地址以及数据方向

![image-20261121001057904](stm32c8t6学习.assets/image-20261121001057904-179519105942913.png)

I2C 总线上每个从设备拥有独立地址，常用 7 位地址，地址后紧跟一位读写位 R/W，该位为 1 代表主机读取从机数据，为 0 代表主机向从机写入数据；

读时从机控制 SDA，写时主机控制 SDA。

#### 响应

![image-20261121001326610](stm32c8t6学习.assets/image-20261121001326610-179519120965315.png)

I2C 传输地址与数据时都带有响应，分为 ACK 应答和 NACK 非应答；每传输 8 位后进入第 9 个时钟，发送端释放 SDA，由接收端控制 SDA，拉低 SDA（低电平） 为 ACK，表示希望对方继续发送，拉高 SDA（高电平） 为 NACK，表示结束本次传输。

I2C **以字节为单位**传输数据，1 字节等于 8bit，所以每次先发 8 位数据，第 9 个时钟用来做 ACK/NACK 应答。

I2C 协议规定，**任何一个字节都是先发最高位 D7，后发最低位 D0**

#### OLED

OLED（SSD1306，0.96 寸 I2C）

1. 硬件基础：属于自发光屏幕，无背光，功耗低、对比度高；模块 I2C 从地址常见 0x78/0x7A，VCC 接 3.3V，必须和单片机共地，SDA、SCL 接 IO，支持硬件 I2C 或者软件模拟 I2C，软件 I2C 移植方便，硬件 I2C 占用 CPU 资源更少。
2. 通信规则：遵循标准 I2C 协议，主机发送从地址 + 读写位，写操作用得最多；发送内容分为命令和数据两类，命令用来配置驱动芯片，比如开关显示、设置显存寻址模式、调整对比度，数据是像素点阵信息，SSD1306 依靠 ACK 应答判断接收是否正常。
3. 显存存储：内部显存规格 128×64，分成 8 页，每页 128 字节，1 字节的 8 个 bit 对应同一纵向一列的 8 个像素，填充数据是按页、按列写入，不是常规 XY 坐标顺序，这也是取模、绘图的关键，文字、图片都需要提前用取模软件生成点阵数组，再写入显存对应位置。
4. 驱动流程：上电后先发一整套初始化命令配置 SSD1306，接着清屏，之后往显存写点阵数据完成刷新；I2C 一般用 400K 速率，单纯文字显示足够，高频动画容易卡顿。
5. 常见故障：屏幕不亮、花屏大多是 I2C 地址错误、没有共地、时序延时不对、页 / 列地址配置出错。

OLED的写时序（多了一层**控制字节**，所以序列变长了）：、

![image-20261121215454744](stm32c8t6学习.assets/image-20261121215454744-17952692979551.png)

1. 起始 S → 从机地址 + R/W#（0 = 写）→ ACK，这一段和标准 I2C 完全一样。
2. 然后**多出来控制字节 Control byte**，这是 SSD1306 自定义的：最高位 Co 决定连续模式，第 6 位 D/C# 用来区分命令和像素数据，低 6 位固定填 0。Co=0 开启连续模式，只发一次控制字节，后面可以连续发很多数据；Co=1 则每发一个字节之前都要重新发控制字节。D/C#=0 代表接下来是配置命令，D/C#=1 代表接下来是显存像素数据。
3. 控制字节发完、收到 ACK 后，再发送真正的命令或者数据字节，之后再等 ACK，全部传输完成发送停止 P。

`Slave Address`这 7bit：`0 1 1 1 1 0 0` 二进制：`0111100` → 十六进制就是 **0x3C**

I2C控制OLED所用函数`HAL_I2C_Master_Transmit`是 STM32 HAL 库硬件 I2C 主机发送函数，由硬件自动生成起始、地址、ACK、停止整套 I2C 时序，实现主机向从机发送数据；

1. 参数 DevAddress 是带读写位的 8 位地址，7 位从地址需要左移 1 位，Size 代表发送字节数量，Size 置 0 时可仅发送从地址，通过 ACK 应答探测设备是否存在；
2. SSD1306 OLED 用该函数通信时，必须在命令 / 数据前附加控制字节，0x00 代表后续是命令，0x40 代表后续是显示数据；
3. 它和`HAL_I2C_Mem_Write`有区别，Mem_Write 会自动多发送一个内部子地址，多用于 EEPROM 这类存储器，不适合 OLED。

```C
/**
 * @file oled.c SSD1306 128*64 I2C OLED｜HAL库
 * @brief 页寻址模式：纵向每8像素为1页，总共8页(PAGE0~PAGE7)；I2C首字节=控制字节：0x00命令 / 0x40显示数据
 */
#include "oled.h"
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>
extern I2C_HandleTypeDef hi2c1;

// OLED_CheckDevice：I2C设备探测，发送0长度报文，只做地址握手；收到ACK说明从机存在、地址正确
ErrorStatus OLED_CheckDevice(uint8_t slave_addr)
{
	uint8_t dummy=0;
	if(HAL_I2C_Master_Transmit(&hi2c1,(slave_addr<<1),&dummy,0,IIC_TIMEOUT)==HAL_OK) return SUCCESS;
	return ERROR;
}

// OLED_WriteByte：单字节I2C发送，I2C帧结构【控制字节 + 1字节载荷】
// cmd=OLED_WR_CMD(0x00) 载荷是SSD1306寄存器命令；cmd=OLED_WR_DATA(0x40) 载荷是像素点阵数据
ErrorStatus OLED_WriteByte(uint8_t cmd,uint8_t byte)
{
	uint8_t buf[2]={cmd,byte};
	if(HAL_I2C_Master_Transmit(&hi2c1,(OLED_SLAVE_ADDR<<1),buf,2,IIC_TIMEOUT)==HAL_OK) return SUCCESS;
	printf("OLED_WriteByte写入失败：cmd=0x%02X byte=0x%02X\r\n",cmd,byte);
	return ERROR;
}

// OLED_WriteBuffer：批量连续写入，适合整页刷屏；buf[0]固定为控制字节，后面拼接数据，总长度num+1
// 限制buf大小256，防止栈溢出；SSD1306页模式下同一页内可以连续写列地址自动自增
ErrorStatus OLED_WriteBuffer(uint8_t cmd,uint8_t *buffer,uint32_t num)
{
	uint8_t buf[256];
	if(num>sizeof(buf)-1) return ERROR;
	buf[0]=cmd; memcpy(&buf[1],buffer,num);
	HAL_StatusTypeDef status=HAL_I2C_Master_Transmit(&hi2c1,OLED_SLAVE_ADDR<<1,buf,num+1,IIC_TIMEOUT);
	if(status==HAL_OK) return SUCCESS;
	printf("OLED_WriteBuffer写入失败：cmd=0x%02X len=%u \r\n",cmd,num);
	return ERROR;
}

// OLED_SetPos：设置显示光标位置，y=页号0~7，x=列0~127
// SSD1306硬件要求：页命令0xB0+y；列地址必须拆成高4位、低4位两条命令下发
void OLED_SetPos(uint8_t y,uint8_t x)
{
	uint8_t pos_buf[3]={y+0xB0,((x&0xf0)>>4|0x10),(x&0x0F)};
	OLED_WriteBuffer(OLED_WR_CMD,pos_buf,sizeof(pos_buf));
}

// OLED_Fill：整页循环填充；fill_data=0x00所有bit0→黑点阵关闭；0xFF所有bit1→点阵点亮
// 128*64屏一共8页，每页固定128列像素，一页一次性批量写入效率更高
void OLED_Fill(uint8_t fill_data)
{
	uint8_t data_buff_temp[128];
	memset(data_buff_temp,fill_data,128);
	for(uint8_t i=0;i<8;++i){ OLED_SetPos(i,0); OLED_WriteBuffer(OLED_WR_DATA,data_buff_temp,OLED_ARRAY_SIZE(data_buff_temp)); }
}

void OLED_CLS(void) { OLED_Fill(0x00); }        // 清屏：全部像素置0
void OLED_FillFull(void) { OLED_Fill(0xff); }   // 全屏点亮测试：全部像素置1，用来排查屏幕、通信是否正常

// OLED_Init：SSD1306上电初始化序列；先等待设备握手成功，再依次配置寻址模式、扫描方向、时序、升压，最后开显示
void OLED_Init(void)
{
	HAL_Delay(100);                             // 上电等待电源稳定，避免I2C时序异常
	while(OLED_CheckDevice(OLED_SLAVE_ADDR)!=SUCCESS); // 阻塞等待OLED应答，硬件没接好程序卡在这
	OLED_WriteByte(OLED_WR_CMD,0xAE);    // 0xAE：关闭显示，初始化前先关屏
	OLED_WriteByte(OLED_WR_CMD,0x20);    // 0x20：设置内存寻址模式命令
	OLED_WriteByte(OLED_WR_CMD,0x02);    // 0x02：选择页寻址模式（本驱动全程使用页寻址）
	OLED_WriteByte(OLED_WR_CMD,0xB0);    // 0xB0：设置初始页地址PAGE0
	OLED_WriteByte(OLED_WR_CMD,0xA1);    // 0xA1：SEG列映射反向，左右翻转（A0=正常）
	OLED_WriteByte(OLED_WR_CMD,0xC8);    // 0xC8：COM扫描方向反向，上下翻转（C0=正常）
	OLED_WriteByte(OLED_WR_CMD,0x00);    // 列地址低4位初始值0
	OLED_WriteByte(OLED_WR_CMD,0x10);    // 列地址高4位初始值0
	OLED_WriteByte(OLED_WR_CMD,0x40);    // 0x40：显示RAM起始行地址
	OLED_WriteByte(OLED_WR_CMD,0x81); OLED_WriteByte(OLED_WR_CMD,0xff); // 0x81：对比度设置，范围0~0xFF
	OLED_WriteByte(OLED_WR_CMD,0xA1);    // 再次设置SEG映射
	OLED_WriteByte(OLED_WR_CMD,0xA6);    // 0xA6：正常显示；0xA7：反色显示（1变黑，0变白）
	OLED_WriteByte(OLED_WR_CMD,0xA8); OLED_WriteByte(OLED_WR_CMD,0x3F); // 0xA8：多路复用率，0x3F对应64行
	OLED_WriteByte(OLED_WR_CMD,0xA4);    // 0xA4：显示跟随RAM数据；0xA5：强制全屏点亮忽略RAM
	OLED_WriteByte(OLED_WR_CMD,0xD3); OLED_WriteByte(OLED_WR_CMD,0x00); // 0xD3：显示垂直偏移量
	OLED_WriteByte(OLED_WR_CMD,0xD5); OLED_WriteByte(OLED_WR_CMD,0xF0); // 0xD5：时钟分频+振荡频率，越高刷新越快
	OLED_WriteByte(OLED_WR_CMD,0xD9); OLED_WriteByte(OLED_WR_CMD,0x22); // 0xD9：预充电周期，影响OLED发光稳定性
	OLED_WriteByte(OLED_WR_CMD,0xDA); OLED_WriteByte(OLED_WR_CMD,0x12); // 0xDA：COM引脚硬件配置，12864常用0x12
	OLED_WriteByte(OLED_WR_CMD,0xDB); OLED_WriteByte(OLED_WR_CMD,0x20); // 0xDB：VCOMH取消电平，影响残影、对比度
	OLED_WriteByte(OLED_WR_CMD,0x8D); OLED_WriteByte(OLED_WR_CMD,0x14); // 0x8D：DC-DC电荷泵使能，0x14开启升压，OLED必须开
	OLED_WriteByte(OLED_WR_CMD,0xAF);    // 0xAF：开启显示
	OLED_FillFull(); OLED_CLS();         // 先全亮自检，再清屏准备绘图
}

// OLED_ShowChinese：16*16汉字，纵向占连续2页（每页8像素，2页合计16像素高度）；n是汉字在字库数组里的索引
// 字库存储规则：一个汉字拆成上下两块，data_cn[n*2]上半页，data_cn[n*2+1]下半页
void OLED_ShowChinese(uint8_t y,uint8_t x,uint8_t n,const uint8_t data_cn[][16])
{
	OLED_SetPos(y,x); for(uint8_t i=0;i<16;++i) OLED_WriteByte(OLED_WR_DATA,data_cn[n*2][i]);
	OLED_SetPos(y+1,x); for(uint8_t i=0;i<16;++i) OLED_WriteByte(OLED_WR_DATA,data_cn[n*2+1][i]);
}
void OLED_ShowChinese_F16X16(uint8_t line,uint8_t offset,uint8_t n) { OLED_ShowChinese(line*2,offset*16,n,chinese_library_16x16); }

// OLED_ShowChar：单ASCII字符绘制；字符偏移addr=char_data-32，字库数组从空格(ASCII=32)开始存放
// TEXTSIEZ_F6X8：单行，只占1页；TEXTSIEZ_F8X16：两行，占连续2页，上8字节、下8字节
void OLED_ShowChar(uint8_t y,uint8_t x,uint8_t char_data,uint8_t textsize)
{
	uint32_t addr = char_data - 32;
	switch(textsize)
	{
		case TEXTSIEZ_F6X8:
			OLED_SetPos(y,x); for(uint8_t i=0;i<6;++i) OLED_WriteByte(OLED_WR_DATA,ascii_6x8_code[addr][i]);
			break;
		case TEXTSIEZ_F8X16:
			OLED_SetPos(y,x); for(uint8_t i=0;i<8;++i) OLED_WriteByte(OLED_WR_DATA,ascii_8x16_code[addr][i]);
			OLED_SetPos(y+1,x); for(uint8_t i=0;i<8;++i) OLED_WriteByte(OLED_WR_DATA,ascii_8x16_code[addr][i+8]);
			break;
		default: break;
	}
}
// OLED_ShowString：字符串循环打印，遇到'\0'终止；每个字符横向偏移textsize个像素
void OLED_ShowString (uint8_t y,uint8_t x,uint8_t * string_data,uint8_t textsize)
{
	for(uint8_t i=0;*string_data!='\0';++i) OLED_ShowChar(y,x+i*textsize,*string_data++,textsize);
}
void OLED_ShowString_F8X16(uint8_t line,uint8_t offset,uint8_t * string_data) { OLED_ShowString(line*2,offset*8,string_data,TEXTSIEZ_F8X16); }

// OLED_DrawBitMap：图片绘制函数；SSD1306页模式只能按页对齐写入，y不是8倍数时向上对齐到页边界
// page_start：起始页号；page_count：图像占用页数；自带边界裁剪，超出128列、8页范围自动截断防止越界
// bitmap数据格式：按【页内列顺序】存放，和SSD1306 RAM排布一致，不是普通BMP行优先
void OLED_DrawBitMap(uint8_t x,uint8_t y,uint8_t width,uint8_t height,const uint8_t* bitmap)
{
	uint8_t page_start,page_count,x_end; uint32_t raw_size,j=0;
	if(y%8!=0) y=(y/8+1)*8;                  // 向上对齐到8像素页边界，页寻址不支持页内偏移写入
	page_start = y/8;
	page_count=(height+7)/8;                  // 向上取整，计算图像一共占用多少页
	if(x>=128) return; if(x+width>128) width=128-x; // 横向裁剪
	if(page_start>=8) return; if(page_start+page_count>8) page_count=8-page_start; //纵向裁剪
	raw_size=width*page_count; if(raw_size>1024) raw_size=1024; //限制最大数据量防溢出
	x_end=width+x;
	for(uint8_t page=0;page<page_count;page++)
	{
		OLED_SetPos(page_start+page,x);
		for(uint16_t col=x;col<x_end;col++)
		{
			OLED_WriteByte(OLED_WR_DATA,bitmap[j++]);
			if(j>=raw_size) return;
		}
	}
}

```



#### MAX30102	

心率血氧检测模块是一种集成了红外光和红光 LED、光电探测器以及信号处理电路的设备，利用人体组织在血管搏动时造成透光率不同来实时监测心率和血氧饱和度，主芯片为 MAX30102，使用 IIC 接口通信。

MAX30102 芯片的 FIFO 数据寄存器可存储 32 个**数据样本**，每个样本大小取决于配置通道的数量。 

当配置为 **Heart Rate** 模式时，每个样本由一个 IR 通道组成，3 个字节数据大小。 

当配置为 **SpO2** 模式时，每个样本由 RED 和 IR 两个通道组成，6 个字节的数据大小，前 3 个字节为 RED 数据，后 3 个字节为 IR 数据，因此 FIFO 最多可以存储 192 个字节的数据。

读取 FIFO_DATA 寄存器时，不会自动递增 I2C 寄存器地址，而是从同一个地址反复读取数据，在 Heart Rate 模式下，一个样本为 3 个字节数据，需要调用 3 次 I2C 字节读取才能获得一个完整的样本。

**FIFO:先进先出缓冲区**，ADC 不停采集红光、红外光的数值，如果单片机读取慢一点，新采样的数据不能直接覆盖旧数据，不然数据丢了。 采样出来的数字先放进 FIFO 里排队，单片机有空了再从 FIFO 按顺序读。**先采进来的，先读出去**。

![image-20261124195810776](stm32c8t6学习.assets/image-20261124195810776-17955214936971.png)

MAX30102 采用**大端传输**：ADC 数值的高位放在最先读出的 BYTE1，低位放在最后读出的 BYTE3，bit 权重从 BYTE1 往 BYTE3 依次降低，所以看起来是从高到低顺着存放；这个排布是芯片硬件固定定义的，和 FIFO、STM32 无关，读出时直接用`buf[0]<<16 | buf[1]<<8 | buf[2]`拼接，正好匹配高位在前、低位在后的顺序。

![image-20261124200819466](stm32c8t6学习.assets/image-20261124200819466-17955221012033.png)

血氧模块硬件决定的数据左对齐，最高位 MSB（FIFO_DATA [17]）永远固定在最左边，有效 bit 从左往右排，右边的空白 bit 是无效位。

![image-20261124203233047](stm32c8t6学习.assets/image-20261124203233047-17955235550135.png)

单字节写时序图：

主机先发送起始信号 S，接着送出 7 位从机地址加写位 R/W=0，等待芯片应答 ACK 后，再发送目标寄存器地址，收到应答后继续发送待写入的数据字节，芯片内置地址指针支持自动递增，方便连续写入多个寄存器，全部传输完成后主机发送停止信号 P 结束本次通信。



硬件 IIC 驱动 MAX30102 的流程：

先配置 SCL、SDA 为复用开漏输出、INT 为浮空输入，初始化硬件 IIC，封装单字节读写与多字节读取函数；

再写寄存器配置采样率、工作模式、LED 电流完成模块初始化；

等待 INT 中断触发后读取 FIFO_DATA 的数据，对采样数据做滤波，最后依据红外光信号变化，用算法算出心率。



**FIR** 滤波器：

IR 有限冲激响应滤波器通过对当前以及历史采样点加权求和，实现对 PPG 光电容积信号的平滑处理。MAX30102 采集的红外与红光信号十分微弱，容易混入环境光漂移、手部抖动、电路干扰等噪声。人体心跳对应的频率范围为 30~180 次 / 分钟，换算后是 0.5Hz~3Hz，因此设计 0.5Hz 至 3Hz 的带通 FIR 滤波器，保留心跳对应的有效脉动信号，滤除低频基线漂移和高频干扰噪声，提升后续心率、血氧算法的计算精度，减少数值跳变与误判。

#### VL53L0X

VL53L0X 是 ST 的 ToF 飞行时间激光测距，发射 940nm 不可见红外激光，芯片内部 SPAD 单光子探测器接收反射光，它不是靠反射光强判断距离，而是统计光子往返时间换算距离，受物体颜色、反光率影响比红外测距小很多，属于 Class1 安全激光，默认 I2C 地址 0x29

- 0x29 << 1 | 0 = **0x52（8-bit 写地址）**
- 0x29 << 1 | 1 = **0x53（8-bit 读地址）**

引脚方面，VIN 接 3.3~5V，模块自带稳压转成芯片需要的 2.8V；GND 和单片机共地；SDA、SCL 接 STM32 硬件 I2C 的数据线、时钟线；XSHUT 是低**电平有效**的硬件关断引脚，拉高模块运行、拉低休眠，多模块并联时靠这个引脚分时上电修改 I2C 地址，避免地址冲突；GPIO1 是开漏输出的中断引脚，测量完成或者距离超出阈值时触发信号，可接单片机外部中断，不用也可以悬空，采用轮询读取数据。

完整配置 

1. **硬件复位唤醒** 先拉低 XSHUT 引脚，保持至少 1ms，给芯片硬件复位；再拉高 XSHUT，等待芯片上电、固件启动，进入软件待机 Sw Standby。

> 注意：XSHUT 默认板载上拉，悬空是唤醒状态，多模块必须靠 XSHUT 逐个单独上电修改 I2C 地址。

1. **I2C 通信基础检查** 使用 I2C 总线，7 位从机地址`0x29`（总线写地址 0x52，读地址 0x53），单片机通过 I2C 和芯片通信，确认可以正常应答。
2. **芯片初始化与校准（内置 API 完成）** 发送初始化指令，完成 SPAD 阵列配置、参考校准、温度补偿校准，这一步是 VL53L0X 必须的，不校准距离误差很大。
3. **配置测距参数** 设置**测量时间预算 Timing Budget**（决定精度和速度）；选择测距模式：单次 / 连续 / 连续定时；如果是连续定时模式，额外配置测量间隔周期。 同时配置 INT (GPIO1) 中断功能：测量完成后 INT 拉低通知单片机。
   1. **单次测距**：调用一次 API，只测一次；测完自动回到软件待机，等待下次启动。
   2. **连续测距**：启动后循环测量，一次结束立刻开启下一次；需要发停止命令，并且等当前这一轮测量结束，才进入软件待机。
   3. **连续定时测距**：启动后循环测量，一次测量完成后，先等待用户设定好的间隔时间，再开始下一次；同样需要停止命令，在本次测量完成后待机。
4. **启动测距** 主机下发 START 命令，芯片进入对应测距流程。

进入 VL53L0X_init：配 I2C2（400kHz、7 位地址）、配 PB8 输出和 PB9 下降沿中断、用 XSHUT 拉低 30ms 再拉高 30ms 让模块彻底复位、必要时改地址、依次调 DataInit 初始化结构体、StaticInit 写调参寄存器、PerformRefCalibration 做 VHV 和相位校准、PerformRefSpadManagement 管理 SPAD 阵列、SetDeviceMode 设成单次测量，最后写 SIGMA 阈值、SIGNAL 阈值、时间预算和 VCSEL 周期。

**驱动流程**

ST 官方提供的是一套与硬件无关的 C 库，它把“读写寄存器”抽象成八个函数，交给使用者按自己的平台实现。所以我的工作只有两部分：一是平台适配层，用 HAL 的 `I2C_Mem_Write` 和 `Mem_Read` 把这八个函数填上；二是业务层，把初始化、启动测量、读结果串成流程。中间的测距算法、寄存器配置、校准逻辑都在官方库里，我没必要重写，也不可能重写。这点在面试里我想强调一下：**能用库解决的部分就不要自己造，工程师的价值在于把库和硬件接好，并知道每一层边界在哪。**

初始化顺序有要求。先配时钟到 72 兆，再初始化 I2C2，PB10、PB11 复用开漏、400K 速率；然后配 GPIO，PB8 接 XSHUT 做硬件复位，PB9 接模块的 GPIO1 做中断输入。XSHUT 拉低 30 毫秒再拉高，目的是让模块回到默认地址和干净的寄存器状态，这样后面所有配置都从确定起点开始。接着依次调用 DataInit 建立设备结构体、StaticInit 写整张调参表、PerformRefCalibration 做 VHV 和相位校准、PerformRefSpadManagement 管理 SPAD 阵列、SetDeviceMode 设成单次测量，最后写 SIGMA 和 SIGNAL 两个阈值、测量时间预算、VCSEL 脉冲周期。这几项直接决定量程、精度和速度，我用一个数组存了四组模式，切换时一次性写进去。

**1. `VL53L0X_DataInit` —— 建立设备结构体**

它的作用是把芯片内部的状态和 NVM 里保存的校准数据读入 `VL53L0X_Dev_t` 结构体，并做一次软复位。它并不是初始化硬件，而是在软件侧建立这台设备的信息记录，让后续 API 通过这个结构体里的地址、通信方式、状态字段与芯片通信。如果这一步失败，通常说明 I2C 不通或者芯片没上电。

**2. `VL53L0X_StaticInit` —— 写一组固定调参值**

它向芯片内部几十个寄存器写入出厂默认值，包括 SPAD 阵列配置、VCSEL 参数、各种补偿系数，并读取 NVM 做校验。这一步相当于把芯片从零状态调整为可工作状态。如果跳过，芯片虽然能通信，但测出的数据是乱的。

**3. `VL53L0X_PerformRefCalibration` —— 参考校准**

它让激光发射一次、打在内部参考上，测出两个关键参数：**VHV** 是给 SPAD 阵列供电的高压偏置，**PhaseCal** 是相位校准值，用来抵消电路本身造成的固定延迟。可以把它理解成电子秤的“去皮”：不做这一步，读出的距离会带一个系统性偏差。正常值都在几十的量级；如果是 0 或上千，说明校准没有成功。

**4. `VL53L0X_PerformRefSpadManagement` —— SPAD 阵列管理**

SPAD 是接收光子的单光子雪崩二极管，芯片里有一整片这样的单元，但并非每个都完好。这一步会清点哪些单元可用、坏点如何绕开，得到可用数量 `refSpadCount`。说白了就是“点一遍能用的像素”，以保证后续接收光子时使用的是有效单元。

**5. `VL53L0X_SetDeviceMode` —— 设置工作模式**

`VL53L0X_DEVICEMODE_SINGLE_RANGING` 表示单次测量：你让它测一次，它测完就停止。其他模式还有连续测量和定时测量。单次测量最容易控制，主循环每秒测一次就是使用这个模式。

**6. SIGMA 阈值 —— 数据是否抖动**

它是标准差阈值，单位毫米。芯片一次测量会采很多点并计算平均值；如果这些点的离散程度超过阈值，就认为数据不可信，返回状态 1（Sigma Fail）。代码里默认值是 18mm，意思是“采样点之间的差异超过 18mm 就不要这个结果”。

**7. SIGNAL 阈值 —— 回波是否足够强**

它是回波强度阈值，单位 MCPS（兆计数每秒，即每秒接收到多少光子）。低于阈值说明反射光太弱，芯片返回状态 2（Signal Fail）。代码里默认值是 0.25 MCPS，长距离模式会放宽到 0.1。调试时打印实际信号值，如果信号是 0.00，就说明一个光子都没收到，问题在光路，而不是阈值。

**8. 测量时间预算 —— 测多快、测多准**

它表示一次测量最多可以花多少微秒。预算越长，采样次数越多、平均后越稳定，但测量越慢。代码里的三组设置是：默认 33ms、高精度 200ms、高速 20ms。这是“精度换速度”的直接体现，和相机的快门时间类似。

**9. VCSEL 脉冲周期 —— 激光的节拍**

它控制激光每次发射的脉冲宽度，分为预备阶段和最终阶段两个值。值越大，单次测量能覆盖的距离越远，但时间预算也必须相应增加。常规是 14 和 10，长距离模式放宽到 18 和 14。注意必须**先设时间预算、再设脉冲周期**，顺序反了预算会算错。



测量流程在 `VL53L0X_Task` 里。先清中断标志，调 `StartMeasurement` 触发一次测量，这个函数不阻塞，只是往启动寄存器写一个字节。然后等 PB9 的下降沿中断，模块测完会把 GPIO1 拉低，中断回调里只做一件事：把标志置一。主循环轮询这个标志，带 5 秒超时保护。标志到了就调 `GetRangingMeasurementData` 读回距离和状态，用 `GetRangeStatusString` 把 0 到 5 的状态码翻译成可读文字，最后 `ClearInterruptMask` 清掉模块内部的中断，否则引脚一直是低电平，下一轮等不到新的下降沿，表现就是测一次就卡住。



一个是中断标志必须加 `volatile`，不加的话开优化后编译器会把等待循环优化没，程序直接卡死；另一个是调试方法。一开始距离一直读 0，我没有继续盯代码，而是先读 Model ID，确认芯片真的是 L0X 而不是 L1X，再打印回波强度 MCPS，发现是 0，说明一个光子都没收到。这直接把问题从“程序”排除到了“光路和供电”，最后确实是硬件层面的原因。

 **共享标志：`volatile`**是 C 语言里的一个修饰符，用来告诉编译器“这个变量的值随时可能被我们看不见的东西改掉，每次使用时都必须去内存里重新读，不许优化

```c
volatile uint8_t vl53l0x_int_flag = 0;

void HAL_GPIO_EXTI_Callback(uint16_t pin) {
    if (pin == VL53L0X_INT_Pin) vl53l0x_int_flag = 1;   // 中断写
}

while (vl53l0x_int_flag == 0) {                          // 主循环读
    if (timeout++ > 1000) return VL53L0X_ERROR_TIME_OUT;
    HAL_Delay(5);
}
```

编译器按单线程语义优化，认为循环内该变量不会变，于是把它缓存进寄存器、不再重新加载，导致中断写入的 1 永远不可见。加上 `volatile` 强制每次访存。

当前代码之所以还能跑，是因为循环体调用了外部函数 `HAL_Delay`；编译器无法证明它不修改全局变量，只能保守地重新加载。`volatile` 只保证可见性，不保证原子性。

#### MPU6050

MPU6050 六轴传感器可采集三轴加速度、三轴角速度以及温度；内置 DMP 数字运动处理器，在芯片内部完成滤波与姿态融合，主控通过 I2C 读取姿态解算结果。

AD0（I2C 地址选择引脚）用来修改 MPU6050 的 7 位从机地址：AD0 拉低（接 GND）：7 位地址 0x68；AD0 拉高（接 VCC）：7 位地址 0x69

**配置流程：**

1. 初始化 STM32 外设：配置 I2C 对应的 SDA、SCL 引脚，选择硬件 I2C 或者软件模拟 I2C；如果使用 INT 中断引脚，配置对应 GPIO 为下降沿触发的外部中断，同时配置 NVIC 中断优先级；如果后续要外接磁力计组成九轴，配置 AUX 辅助 I2C 为旁路模式，让主控可以直接访问磁力计；最后调用 I2C 设备探测函数，使用对应的从机地址测试通信，确认 MPU6050 硬件连接正常、可以正常应答。

   ```c
   void MPU6050_Init(void)
   {
       uint8_t id = 0;
       // 1. 唤醒 MPU6050
       HAL_Delay(500);                          // 等待芯片稳定
       MX_I2C2_Init();                          // 初始化 I2C 外设
       MPU6050_GPIO_Init();                     // 初始化 MPU6050 的 GPIO 引脚
       // 兼容芯片：0x68=MPU6050，0x70=MPU6500，0x71=MPU9250
       id = MPU6050_ReadID();
       while (id != 0x68 && id != 0x70 && id != 0x71) // 检查芯片 ID 是否正确
       {
           printf("未检测到MPU6050，请检查连接！(ID=0x%02X)\r\n", id);
           HAL_Delay(500);
           id = MPU6050_ReadID();
       }
       printf("检测到芯片 ID: 0x%02X\r\n", id);
       MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x00); // 唤醒 MPU6050，清除睡眠位
       // 2. 配置采样率分频器（可选）
       MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV, 0x07); // 设置采样率为 1kHz / (1 + 7) = 125Hz
       // 3. 配置低通滤波器（DLPF）
       MPU6050_WriteReg(MPU6050_REG_CONFIG, MPU6050_DLPF_6); // 设置低通滤波器为 DLPF_6（带宽5Hz）
       // 4. 配置陀螺仪量程
       MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG, MPU6050_GYRO_FS_2000); // 设置陀螺仪量程为 ±2000 °/s
       // 5. 配置加速度计量程
       MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00); // 设置加速度计量程为 ±2g
       // 6. 配置中断引脚和中断使能（可选）
       MPU6050_WriteReg(MPU6050_REG_INT_PIN_CFG, 0xA0); // 中断引脚配置，推挽输出，低电平有效，读取清除标志位
       MPU6050_WriteReg(MPU6050_REG_INT_ENABLE, 0x01); // 启用数据准备就绪中断
         MPU6050_ClearInterrupt(); // 清除中断标志位
   
   }
   
   ```

   **关键：**

   **`MPU6050_ReadID()`，可能是硬件问题，芯片被识别成mpu6500导致地址变更为0x70才能读取**

   **中断锁存卡死**：`INT_PIN_CFG = 0xA0` 开了锁存：INT 拉低后会一直保持，直到读 `INT_STATUS(0x3A)`清除

2. MPU6050 唤醒与时钟配置：向 PWR_MGMT_1 寄存器写入复位命令，触发芯片软件复位，等待足够延时保证复位完成；上电后芯片默认处于休眠状态，需要清零休眠位唤醒传感器；配置时钟源 CLKSEL，选择陀螺仪 X 轴作为时钟源，舍弃精度较差的内部 8M RC 振荡器，保证采样时钟稳定。

3. 传感器参数配置：写入 SMPLRT_DIV 寄存器设置采样分频值，结合 DLPF 带宽算出最终采样输出速率；写入 CONFIG 寄存器的 DLPF_CFG 位，配置低通滤波带宽，抑制高频振动噪声；写入 GYRO_CONFIG 寄存器设置陀螺仪量程 FS_SEL，写入 ACCEL_CONFIG 寄存器设置加速度计量程 AFS_SEL；按需配置 FIFO_EN 寄存器，选择需要存入 FIFO 的数据项；配置 INT_PIN_CFG 设置中断引脚电气模式，再配置 INT_ENABLE 寄存器开启需要的中断源，例如数据就绪中断、FIFO 溢出中断、DMP 就绪中断。

4. MPU6050 的加速度、陀螺仪、温度原始数据，都是16 位有符号数，拆成高字节、低字节，连续放在一组寄存器：MPU6050 是大端存储：高字节在前，低字节在后

   ```c
   void MPU6050_ReadAcc(short *accel_data) {
     uint8_t buffer[6];
     if (MPU6050_ReadBuffer(MPU6050_REG_ACCEL_XOUT_H, buffer, 6) == HAL_OK) {
       // 将读取到的加速度数据转换为 16 位有符号整数
       accel_data[0] = (int16_t)((buffer[0] << 8) | buffer[1]);
       accel_data[1] = (int16_t)((buffer[2] << 8) | buffer[3]);
       accel_data[2] = (int16_t)((buffer[4] << 8) | buffer[5]);
     }
   ```

   **传递内存地址，让函数直接修改调用方原始变量**

   ```c
   void MPU6050_ReadTemp(short *temp_data) {
     uint8_t buffer[2];
     if (MPU6050_ReadBuffer(MPU6050_REG_TEMP_OUT_H, buffer, 2) == HAL_OK) {
       // 将读取到的温度数据转换为 16 位有符号整数
       *temp_data = (int16_t)((buffer[0] << 8) | buffer[1]);
     }
   }
   void MPU6050_ReturnTemp(float *temp_celsius) {
     short temp_raw;
     MPU6050_ReadTemp(&temp_raw);
     *temp_celsius = (temp_raw / 340.0f) + 36.53f; // 转换为摄氏度
   }
   ```

   温度一个道理，`MPU6050_ReadTemp`只是传感器内部 ADC 输出的原始 16 位有符号数，既不是摄氏度，也不是华氏度；**340（温度灵敏度）和 36.53（温度偏移）是硬件固定的，不能通过寄存器配置修改**

5. 应用层就很简单了，中断读取即可

   ```c
   void MPU6050_Task(void){
       if (mpu6050_int_flag)                  // 判断 MPU6050 中断标志是否置位
   {
       mpu6050_int_flag = 0;            // 清除中断标志
       short acc[3] = {0};              // 存放加速度原始数据的数组
       short gyro[3] = {0};             // 存放陀螺仪原始数据的数组
       short tempRaw = 0;               // 存放温度原始数据
       float temperature = 0.0f;        // 存放计算后的温度值（摄氏度）
   
       MPU6050_ReadAcc(acc);            // 读取加速度数据
       MPU6050_ReadGyro(gyro);          // 读取陀螺仪数据
       MPU6050_ReadTemp(&tempRaw);      // 读取温度原始数据
       MPU6050_ReturnTemp(&temperature);// 计算温度值并返回
   
       printf("加速度：X=%d Y=%d Z=%d\r\n", acc[0], acc[1], acc[2]);      // 打印加速度
       printf("陀螺仪：X=%d Y=%d Z=%d\r\n", gyro[0], gyro[1], gyro[2]);    // 打印陀螺仪
       printf("温度原始值：%d，温度：%.2f 摄氏度 \r\n", tempRaw, temperature);// 打印温度
   
       MPU6050_ClearInterrupt();        // 清除 MPU6050 中断标志
   }
   ```



### SPI

#### SPI和I2C区别

SPI是同步**全双工**通信（同一时钟边沿一边发、一边收，收发同步进行），一般使用SCLK、MOSI、MISO、CS四根信号线，依靠独立CS片选引脚区分不同从机，**推挽输出无需上拉电阻**，通信速率高，但协议本身没有ACK应答，需要提前匹配CPOL、CPHA时序模式，多用于W25Q闪存、高速ADC、SPI屏幕这类对速度要求高的外设，**不支持多主机**。

I2C是同步**半双工**通信（SDA 一根线，同一时间只能发或者收，不能同时收发），只需要SCL、SDA两根线，依靠设备地址识别从机，总线可挂载多个器件，**开漏输出必须添加上拉电阻**，每传输一字节**自带ACK**应答方便排查通信故障，通信速率偏低，协议时序固定，很适合MPU6050、MAX30102、OLED这类低速传感器与小型外设。

#### 物理层

1. SPI 的 SCK、MOSI、MISO 是**共用总线**，所有从机并联在这三根线上；**每个从机单独一根 NSS (CS) 片选线**，有几个从机就要几根 NSS。SPI 没有设备地址，靠拉低 NSS 选中从机，拉低开始通信、拉高结束通信。
2. SCK 由主机产生，用来同步数据，数据交换都依赖它，从设备无法独立发起通信，所以只能主机控制从机；通信速度由它决定，整套通信速度由最慢的那个外设限制。
3. MOSI：主机发、从机收；MISO：从机发、主机收。**两根数据线相互独立，同一时钟周期可以同时收发数据，这就是 SPI 全双工的来源**。

#### 协议层

![image-20261130201306143](stm32c8t6学习.assets/image-20261130201306143-17960407883231.png)

NSS（最上方波形）

①：NSS 由高拉低 → 选中从机，通信开始

⑥：NSS 由低拉高 → 释放从机，通信结束 只有 NSS 为低时，从机才会响应 SCK 时钟、收发数据。

SCK（时钟波形） 主机产生的同步时钟，图里是 Mode0（CPOL=0，CPHA=0）：空闲时 SCK 低电平，第一个边沿（上升沿）触发移位输出，第二个边沿（下降沿）采样锁存数据。

②绿色：上升沿，触发移位，把 bit 放到数据线 MOSI/MISO 上

③橙色：下降沿，采样，读取线上的 bit 一组【触发 + 采样】传输 1 个 bit，8 组就传完 1 字节。

MOSI（主机→从机） MSBOUT 是高位先出，LSBOUT 是低位；SPI 默认高位先行（MSB first），主机在时钟驱动下，把数据逐位发给从机。

MISO（从机→主机） MSBIN、LSBIN，从机同步把数据逐位发给主机；同一个时钟周期，MOSI 发 bit、MISO 收 bit，这就是全双工。

![image-20261130201825108](stm32c8t6学习.assets/image-20261130201825108-17960411070163.png)

注：CPOL（Clock Polarity，时钟极性）决定没有通信的时候（空闲状态），SCK 是高还是低

CPOL = 0：空闲时，SCK = 低电平；CPOL = 1：空闲时，SCK = 高电平

CPHA（Clock Phase，时钟相位）决定在时钟的第几个边沿去读取（采样）数据

CPHA = 0：第一个时钟边沿采样；CPHA = 1：第二个时钟边沿采样

| SPI 模式 | CPOL | CPHA | 空闲时 SCK 时钟 | 采样时刻 |
| :------- | :--- | :--- | :-------------- | :------- |
| 0        | 0    | 0    | 低电平          | 奇数边沿 |
| 1        | 0    | 1    | 低电平          | 偶数边沿 |
| 2        | 1    | 0    | 高电平          | 奇数边沿 |
| 3        | 1    | 1    | 高电平          | 偶数边沿 |

#### **STM32F103 SPI 外设特点**

角色：可配置成主机 / 从机

时钟：SPI1 挂载在 APB2（fpcik2=72MHz），最高速率 fpcik/2 = 36MHz；SPI2、SPI3 挂载在 APB1（fpclk1=36MHz），最高速率 fpclk/2 = 18MHz

协议：支持全部 4 种 SPI 模式，可配置帧长 8 位 / 16 位，可选择 MSB 先行（默认）或者 LSB 先行

传输模式：

✅ 双线全双工：MOSI、MISO 两条线，同时收发（最常用）

双线单向：两条数据线合并成同一个方向传输，带宽翻倍

单线模式：只用一根数据线，节省引脚，速度降低

![image-20261130202602414](stm32c8t6学习.assets/image-20261130202602414-17960415646125.png)

#### W25Q64

Flash：非易失性存储器，断电数据不丢失，可反复擦写，用于存代码、数据。分为 NOR Flash、NAND Flash；W25Q64 属于 SPI NOR Flash。

W：Winbond 华邦电子（厂商）；25：SPI Flash 系列；Q：Quad-SPI（四线 SPI，支持高速四线模式）；64：容量 64Mb（兆位），换算：64Mb ÷ 8 = 8MB（兆字节）

| 丝印 | SPI 对应 | 说明                           |
| :--- | :------- | :----------------------------- |
| 3V3  | VCC      | 仅支持 3.3V，严禁 5V 输入      |
| GND  | GND      | 必须与单片机共地               |
| CS   | NSS 片选 | 独立 GPIO 软件控制，低电平选中 |
| DO   | MISO     | **模块输出→单片机输入**        |
| DI   | MOSI     | **单片机输出→模块输入**        |
| CLK  | SCK      | SPI 时钟，主机输出             |

**谁输出，谁就接到对方的输入**，和usart一样

1 页 = 256 Byte（页是最小写入单位，一次页写最多连续写 256 字节）

1 扇区 = 16 页 = 4KB（扇区是最小擦除单位，擦除只能整扇区擦，不能只擦几个字节）

1 块 = 16 扇区 = 64KB（块擦除，一次性擦更大区域）

W25Q64：总容量 8MB，一共 128 块

W25Q64 芯片 ID 是**0xEF16**，0xEF 代表华邦厂商，0x16 代表 **64Mb（兆位）** 容量；存储地址使用 24bit，拆成高、中、低三个字节通过 SPI 发送；FLASH 只能按扇区、块擦除或者全片擦除，写操作单次可以写 1~256 字节，上限就是一页 256 字节。

**软件片选**：CS接普通GPIO，由代码手动拉低拉高，SPI外设不接管这个引脚，优势是灵活，一条SPI总线挂载多个从设备时切换方便，W25Q64驱动基本都用这种；缺点是需要自己控制IO时序，容易忘记拉高释放芯片。 

​	初始化 GPIO，MISO 上拉输入，**MOSI、CLK、CS 全部推挽输出**；直接用代码翻转 IO 电平，模拟 SPI 时序，再编写对应指令。

**硬件片选**：CS接到SPI专用NSS引脚，由SPI硬件自动控制电平，传输时自动拉低、传输结束自动拉高，不用手动操作IO；缺点是硬件NSS数量有限，不方便挂多个从机，STM32F1的硬件SPI还容易出时序bug，工程里很少拿来驱动Flash。

​	先初始化 GPIO，MISO 上拉输入，**MOSI、CLK 复用推挽输出，CS 推挽输出**；再配置 SPI 结构体初始化硬件 SPI，双线全双工；最后对照手册编写各类指令函数。



1. **每次写之前先发写使能指令**；FLASH 只能把 bit 1 改成 0，0 无法直接变回 1，所以写前必须擦除，擦完该区域全部变成 0xFF；擦除最小单位是 4KB 扇区，不能只擦几个字节。

   ```c
   void SPI_FLASH_WriteEnable(void)
   {
       uint8_t cmd = W25Q64_WRITE_ENABLE; // 写使能命令
   
       FLASH_CS_LOW(); // 拉低片选，选中Flash
       if(HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
       {
           // 处理传输错误
           FLASH_CS_HIGH(); // 拉高片选，释放Flash
           printf("SPI传输错误，无法发送写使能命令 \n");
           return;
       }
       FLASH_CS_HIGH(); // 拉高片选，释放Flash
   }
   ```

2. 写操作有 256 字节页缓存，单次最多写一页，超出页尾的数据会**绕回页首覆盖**；**写、擦**(读不用)指令发出后芯片进入**忙状态**，需要查询状态寄存器 BUSY 位，**等待空闲才能继续操作**。

   ```c
   /**
    * @brief  等待W25Q64 Flash写入/擦除操作完成
    * @note   WIP(Write In Progress)位是状态寄存器1的bit0，该位为1代表Flash正在忙
    *         只要WIP=1，就不能发起新的写、擦除指令，必须等它变成0
    * @retval 无
    */
   void SPI_FLASH_WaitForWriteEnd(void)
   {
       uint8_t cmd = W25Q64_READ_STATUS_REGISTER_1;  // 指令：读取状态寄存器1
       uint8_t status = 0;                           // 存放读到的状态寄存器值
   
       do
       {
           FLASH_CS_LOW();                            // 拉低片选，选中Flash芯片
           // 发送读状态寄存器命令
           if (HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
           {
               printf("错误：发送读取状态寄存器命令失败！\r\n");
               FLASH_CS_HIGH();
               break;
           }
           // 接收返回的状态寄存器数据
           if (HAL_SPI_Receive(&hspi1, &status, 1, HAL_MAX_DELAY) != HAL_OK)
           {
               printf("错误：接收状态寄存器失败！\r\n");
               FLASH_CS_HIGH();
               break;
           }
           FLASH_CS_HIGH();                           // 拉高片选，结束本次SPI通信
   
       } while ((status & WIP_FLAG) == SET);          // 判断WIP位，WIP=1就循环继续查询
   }
   
   ```

   

SPI Flash 的每一次操作，都对应一次**片选事务**：片选（CS）由高变低标志事务开始，由低变高标志事务结束。事务内部的字节序列固定为三段：

```c
CS 下降沿 → 【命令码】→【地址】→【数据 / 哑元】→ CS 上升沿
```

```c
void SPI_FLASH_WritePage(uint32_t write_address, uint8_t *buffer, uint16_t length)
{
  //跨页不允许写入
    if (length+(write_address % W25Q64_SPI_FLASH_PAGESIZE) > W25Q64_SPI_FLASH_PAGESIZE)
    {
        printf("写入长度超过页大小限制 \n");
        return; // 超过页大小，直接返回
    }

    SPI_FLASH_WriteEnable(); // 发送写使能命令

    uint8_t tx_buf[4] = {0}; // 命令+地址
    tx_buf[0] = W25Q64_PAGE_PROGRAM; // 页面编程命令
    tx_buf[1] = (uint8_t)((write_address >> 16) & 0xFF); // 地址高字节
    tx_buf[2] = (uint8_t)((write_address >> 8) & 0xFF);  // 地址中字节
    tx_buf[3] = (uint8_t)(write_address & 0xFF);         // 地址低字节


    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, tx_buf, 4 , HAL_MAX_DELAY) != HAL_OK)//发送写入的命令和地址
    {
        FLASH_CS_HIGH();
        printf("SPI传输错误，发送页写入命令失败 \n");
        return;
    }
    // 紧接着发送数据，不要提前拉高CS！
    if(HAL_SPI_Transmit(&hspi1, buffer, length, HAL_MAX_DELAY) != HAL_OK)//发送写入内容
    {
        FLASH_CS_HIGH();
        printf("SPI传输错误，发送写入数据失败 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
    SPI_FLASH_WaitForWriteEnd(); // 等待写入完成
}
```



#### BMP280

通信：**I2C / SPI（4 线、3 线 SPI）**

**CSB:** 默认上拉 → 走 I2C；**只要拉低一次 CSB，芯片就锁死成 SPI 模式，I2C 永久失效，必须重新上电才能切回 I2C**。这是 BMP280 独有的机制，和 W25Q64 不一样，W25Q64 只有 SPI，没有这个切换逻辑。

SCK：I2C 时是 SCL 时钟；SPI 时是 SPI 时钟 SCK

SDI：I2C 时是 SDA 数据线；SPI 时是 MOSI（主机发，芯片收）

SDO：I2C 时用来选从机地址（低 = 0x76，高 = 0x77）；SPI 时是 MISO（芯片发，主机收）

三种工作模式

1. **Sleep 休眠**：默认上电状态，不测量，功耗最低
2. **Forced 强制模式**：发一次采集指令，测完自动回休眠，适合低频采集（最常用）(单次)
3. **Normal 正常模式**：自动循环测量 + 待机，持续采集，自带 IIR 滤波，适合飞控(连续)

![image-20261201150452950](stm32c8t6学习.assets/image-20261201150452950-17961086948321.png)

寄存器本身是 8 位（1 字节），表格里每一个寄存器都是标准 8bit，SPI/I2C 一次传输就是 1 字节，协议只能按 8 字节单元读写。

传感器的 ADC 原始结果是 20bit，20 位塞不下一个字节，所以芯片拆成 3 个 8 位寄存器存放：

```c
uint8_t buf[6];   // 一次读6个8位寄存器：press_msb press_lsb press_xlsb temp_msb temp_lsb temp_xlsb
uint32_t raw_press, raw_temp;

// 读完buf之后拼接
raw_press = ( (uint32_t)buf[0] << 12 ) | ( (uint32_t)buf[1] << 4 ) | ( buf[2] >> 4 );
raw_temp  = ( (uint32_t)buf[3] << 12 ) | ( (uint32_t)buf[4] << 4 ) | ( buf[5] >> 4 );

```

| 寄存器名                           | 地址               | 读写权限 | 功能说明                                                     |
| :--------------------------------- | :----------------- | :------- | :----------------------------------------------------------- |
| calib25~calib00                    | 0x88 ~ 0xA1        | 只读     | 出厂固化的温压校准系数，共 24 字节；上电只读一次保存，后面原始 ADC 值必须用它补偿，否则数值不准 |
| id                                 | 0xD0               | 只读     | 芯片 ID，读出`0x58`代表是 BMP280，用来校验通信是否正常       |
| reset                              | 0xE0               | 只写     | 软件复位；**只有写入 0xB6 才生效**，写其他值无效，读取该寄存器永远返回 0x00 |
| status                             | 0xF3               | 只读     | 状态寄存器；bit0=measuring，1 代表正在采样，0 代表采集完成（类似 W25Q64 的忙标志） |
| ctrl_meas                          | 0xF4               | 可读可写 | 测量控制核心寄存器；bit7~5 温度过采样 osrs_t，bit4~2 压力过采样 osrs_p，bit1~0 工作模式：00 休眠、01/10 强制单次、11 连续 Normal |
| config                             | 0xF5               | 可读可写 | 配置寄存器；bit7~5 是 Normal 模式待机时间 t_sb，bit4~2 是 IIR 滤波 filter，bit0 是 spi3w_en（0 = 四线 SPI，1 = 三线 SPI）；⚠️坑：Normal 模式下写 config 可能被忽略，修改它最好先切到 Sleep 休眠模式 |
| press_msb / press_lsb / press_xlsb | 0xF7 / 0xF8 / 0xF9 | 只读     | 压力原始 ADC 数据，一共 20bit，分 3 个 8 位寄存器存放        |
| temp_msb / temp_lsb / temp_xlsb    | 0xFA / 0xFB / 0xFC | 只读     | 温度原始 ADC 数据，一共 20bit，分 3 个 8 位寄存器存放        |

流程：上电读 calib 校准系数 + 读 ID 校验 → 写 config 设置滤波、SPI 模式 → 写 ctrl_meas 开启测量 → 查 status 等待测量完成 → 读取原始数据做补偿计算。



读：addr | 0x80 （按位或，把 bit7 强制变成 1） 

| 或：只要 0x80 那一位是 1，结果该位一定是 1，其他位保留原来地址 reg | 0x80 → 最高位 = 1，通知 BMP280：本次是读操作

```c
uint8_t SPI_BMP280_ReadReg(uint8_t reg)
{
    uint8_t tx_data[2];
    uint8_t rx_data[2];
    tx_data[0]=reg|0x80;// 寄存器地址最高位置1，标记为SPI读操作
    tx_data[1]=0xFF;
    
    BMP280_CSB_LOW();
    //同时发送 tx_buf 的数据，同步把 MISO 线上收到的数据存进 rx_buf，发送和接收同步进行，字节数量一样。
    HAL_SPI_TransmitReceive(&hspi1,tx_data,rx_data,2,HAL_MAX_DELAY);
    BMP280_CSB_HIGH();
    return rx_data[1];
}
void SPI_BMP280_ReadBuffer(uint8_t reg,uint8_t* buffer,uint32_t size)
{
    uint8_t tx_data=reg|0x80;// 寄存器地址最高位置1，标记为SPI读操作
    
    BMP280_CSB_LOW();
    HAL_SPI_Transmit(&hspi1,&tx_data,1,HAL_MAX_DELAY);//发送寄存器地址
    HAL_SPI_Receive(&hspi1,buffer,size,HAL_MAX_DELAY);//开始陆续读取
    BMP280_CSB_HIGH();
}
```

写：addr & 0x7F （按位与，把 bit7 强制清零） 

& 与：0x7F = 0b01111111，bit7 是 0，相与之后 bit7 直接清 0，低 7 位保留寄存器地址 reg & 0x7F → 最高位 = 0，通知 BMP280：本次是写操作

```c
void SPI_BMP280_WriteReg(uint8_t reg,uint8_t data)
{
    uint8_t tx_data[2];
    tx_data[0]=reg&0x7F;//写操作最高位为0，只保留低 7 位、把最高位（bit7）清零
    tx_data[1]=data;
    BMP280_CSB_LOW();
    HAL_SPI_Transmit(&hspi1,tx_data,2,HAL_MAX_DELAY);
    BMP280_CSB_HIGH();
}
void SPI_BMP280_WriteBuffer(uint8_t reg,uint8_t* buffer,uint32_t size)
{
    uint8_t tx_data=reg&0x7F;//写操作最高位为0，只保留低 7 位、把最高位（bit7）清零
    BMP280_CSB_LOW();
    HAL_SPI_Transmit(&hspi1,&tx_data,1,HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi1,buffer,size,HAL_MAX_DELAY);    
    BMP280_CSB_HIGH();
}
```

检验bug小方法：

看 ADC 的本质是**看没被算法加工过的原始值**——补偿计算会把错误洗干净，21.12℃ 那种“合理数字”可能只是复位值算出来的假象。

判据就三条：**恒定不变** = 没在采样；**正好等于中值**（0x8000、0x80000）= 寄存器还是复位默认值；**全 0 或全 FF** = 总线没通或读错地址。

动作也就三步：raw 和计算结果并排打印（十进制看量级、十六进制看是不是复位值）；给一个已知激励（手指按住、吹气、遮挡）看它动不动，不动的通道就是坏的那一路；多通道对比，温度动而气压不动，问题立刻缩到气压那条链上。



### RS485

RS485 是**差分电气标准（**用两根线的电压差值来传递信号**）**，属于**异步串行通信**，本身没有规定数据包格式；最常用上层协议是 **Modbus-RTU**。 

RS232 是单端串口，容易受干扰、传不远； RS485 相当于**把 RS232 的物理层改掉，上层的串口帧格式（起始位、数据位、校验、停止位）完全不变**。 原来 USART 怎么发字节，现在还是怎么发，只是信号交给 485 芯片转换成差分 A/B 信号去长线传输。

| 接口  | 通信方式 | 拓扑     | 信号线      | 电平特点               | 距离       | 抗干扰 |
| :---- | :------- | :------- | :---------- | :--------------------- | :--------- | :----- |
| TTL   | 全双工   | 点对点   | TX、RX、GND | 0：0~0.4V；1：2.4~5V   | 1m         | 弱     |
| RS232 | 全双工   | 点对点   | TX、RX、GND | 0：+3~+15V；1：-15~-3V | ≤100m      | 较弱   |
| RS485 | 半双工   | 多点总线 | A、B 差分线 | 靠 A-B 压差判断逻辑    | 最远 1200m | 强     |

![image-20261202161942565](stm32c8t6%E5%AD%A6%E4%B9%A0.assets/image-20261202161942565-17961995945971.png)

线型拓扑：所有节点的 A 线并联、B 线并联，是一条共用总线。

每个节点构成：单片机串口控制器（TTL UART） + 485 收发器（MAX485）

单片机侧：TXD → 485 的 DI；RXD ← 485 的 RO（TTL 电平）

**120Ω 终端电阻** 作用：阻抗匹配，抑制信号反射、振铃，防止长线高速下乱码。短距离低速有时候可以省略，工程规范必须加。

**半双工**：同一时间总线只能一个节点发送，其余监听接收，不能同时收发

主从模式：一个主机，多个从机；主机发查询，从机应答。禁止多个节点同时发送，没有硬件仲裁，冲突直接乱码

节点数量：普通芯片最多 32 个节点，增强型最多 256 个

传输距离：9600 波特率，最大约 1200 米；波特率越高，传输距离越短

所有节点收到全部报文，依靠上层协议（Modbus 地址）判断消息是否发给自己

**SIT3088E（RS485 芯片）引脚速记**

- **DE**：发送使能，**高电平有效** → DE=1：芯片进入发送模式；DE=0：发送端高阻
- **/RE**：接收使能，**低电平有效** → /RE=0：芯片进入接收模式；/RE=1：接收端高阻

> 工程常用：**DE 和 /RE 接同一个 GPIO** GPIO 输出高：DE=1、/RE=1 → 发送；GPIO 输出低：DE=0、/RE=0 → 接收

- **DI**：发送数据输入（接单片机 TX） DE=1 时，DI 电平决定 A、B 差分线： DI=0 → A = 低，B = 高 DI=1 → A = 高，B = 低
- **RO**：接收数据输出（接单片机 RX） /RE=0 时，读取 A、B 差分信号转成 TTL 电平： \(A-B \ge -10\mathrm{mV}\) → RO = 高 \(A-B \le -200\mathrm{mV}\) → RO = 低
- **A、B**：RS485 差分总线，A+、B-，总线两根线
- 初始化：RX 配**浮空输入**、TX 配**复用推挽输出**、DIR（DE和RE串联） 配**推挽输出**；然后初始化 UART 的参数、中断优先级，使能接收中断；最后写中断服务函数，把收到的数据和长度缓存到数组里，主循环再处理。

引脚连接

1. 串口 ↔ 串口（CH340、另一个单片机）：**TX 接 RX，交叉**
2. 串口 ↔ TTL-485 转换模块：**TX 接 TXD，RX 接 RXD，直通**



发送：

```c
void RS485_Send(uint8_t* pData,uint16_t size)
{
    HAL_UART_Transmit(&huart3,pData,size,HAL_MAX_DELAY);
    //等待发送完成，确保最后一个字节发送
    //== RESET：TC=0，还没发完，继续等；等到 TC=1，跳出循环
    while (__HAL_USART_GET_FLAG(&huart3,UART_FLAG_TC)==RESET);
    
}
```

接收：

```c
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance==USART3)
    {
        //使用Size，只转发实际收到的字节，不要发满128,发送不定长数据
         HAL_UART_Transmit(&huart3,RS485_RxBuf,Size,HAL_MAX_DELAY);
         //开启接收到空闲中断
         HAL_UARTEx_ReceiveToIdle_IT(&huart3,RS485_RxBuf,RS485_RX_BUF_SIZE);
    }
}
```

### CAN

车、工业最常用差分总线，**多主、自带仲裁、不需要 DE/RE 方向脚**

#### 物理层

![image-20261202235328080](stm32c8t6%E5%AD%A6%E4%B9%A0.assets/image-20261202235328080-17962268102873.png)

电平定义（TJA1050 这类高速收发器）

隐性（Recessive，逻辑 1，总线空闲默认状态） CANH ≈ 2.5V，CANL ≈ 2.5V，差分电压 Vdiff = CANH-CANL < 0.5V 收发器不主动驱动总线，总线是释放状态

显性（Dominant，逻辑 0） CANH ≈ 3.5V，CANL ≈ 1.5V，差分电压 Vdiff > 0.9V

**CAN 位仲裁（非破坏性位仲裁）**：多个节点同时发报文时，从最高位 ID 开始逐位对比；发 1（隐性）的节点遇到总线上 0（显性），就认输，立刻停止发送；发 0 的节点继续发，**不会破坏已经发出的正确位**，所以叫非破坏性。

注：**I2C（多主机 I2C）也有仲裁机制**

原理：SDA 是开漏输出，**低电平 0 覆盖高电平 1**，和 CAN 显性盖隐性逻辑几乎一模一样。 多个主机同时发，逐位对比 SDA；自己发 1 但总线是 0 → 丢失仲裁，立刻退出，低地址的主机赢。

#### 协议层

![image-20261203000902110](stm32c8t6%E5%AD%A6%E4%B9%A0.assets/image-20261203000902110-17962277451625.png)

CAN 是**异步通信，没有单独时钟线**，靠位边沿同步，把 1 个位拆成 4 段，基础时间单元叫 **Tq（时间量子）**

 公式： **1 位 = SS + PTS + PBS1 + PBS2**

1. **SS（同步段，Sync Segment）：固定 1 Tq** 总线边沿（下降沿 / 上升沿）必须落在这个窗口里。 作用：**同步！** 检测到边沿在这里，节点对齐时钟，是同步的基准段。(起到一个硬同步作用)

2. **PTS（传播时间段，Propagation Time Segment）** 补偿**线路、收发器带来的固定传输延迟**。 包含导线延时、TJA1050 收发器的传输延时。

3. **PBS1（相位缓冲段 1）**

4. **PBS2（相位缓冲段 2）** 这两个是**相位缓冲段**，用来吸收两边节点时钟的微小偏差，补偿**收发双方晶振快慢不一致（相位误差、时钟偏差）**，用来做**重同步**。

   重同步：

- 如果采样边沿来得早：延长 PBS1
- 如果采样边沿来得晚：缩短 PBS2

注：RS485 底层就是 **UART（异步串口）**，和 CAN 一样**没有时钟线**，但是**同步方式完全不一样**。UART（RS485）同步原理：靠【起始位】

条件： 假设  $1\mathrm{Tq}=1\mathrm{\mu s}$，1bit一共占19个Tq 1bit

耗时：$T_{bit}=19\times 1\mathrm{\mu s}=19\mathrm{\mu s}$  传输一个比特位要19微秒

$$ \text{波特率} = \frac{1\times 10^6\mathrm{\mu s}}{19\mathrm{\mu s}} \approx 52631.6\ \mathrm{bps} $$

#### **报文**

把同步信号、仲裁 ID、控制命令、有效数据、校验、应答全部打包在一起的比特数据包，就叫报文。

依靠报文，CAN 只用一组差分总线，就能完成同步、总线仲裁、寻址、收发、检错。

| 通信                       | 信号线     | 说明                                         |
| :------------------------- | :--------- | :------------------------------------------- |
| SPI                        | 4 根       | 片选、时钟 SCK、MOSI 数据输出、MISO 数据输入 |
| I2C                        | 2 根       | SCL 时钟线、SDA 数据线                       |
| USART（串口 / RS485 底层） | 2 根       | TX 发送、RX 接收                             |
| CAN                        | 2 根差分线 | CAN_H、CAN_L，两根差分线合起来只表示一路信号 |

#### 数据帧

CAN 数据帧：在原始数据前面加上**起始标签、识别标签**（也就是片选/仲裁）、控制标签；数据尾部加上 **CRC** （循环冗余校验）校验、**应答**、结束标签，按固定格式打包。这些标签替代 SPI 里独立的信号线，接收方按照约定格式解析，还原原始数据。

| 帧类型           | 用途                                       |
| :--------------- | :----------------------------------------- |
| 数据帧           | 节点向外发送有效数据                       |
| 遥控帧（远程帧） | 向别的节点请求对应 ID 的数据               |
| 错误帧           | 通知总线上出现校验 / 传输错误，告知重发    |
| 过载帧           | 通知其他节点：本节点来不及接收，请暂缓发送 |
| 帧间隔           | 分隔数据帧、远程帧，和上一帧隔开           |



![image-20261203002821474](stm32c8t6%E5%AD%A6%E4%B9%A0.assets/image-20261203002821474-17962289043577.png)

1. SOF（帧起始）：1 位，固定显性 0，标志报文开始，触发硬同步

2. 仲裁段：11 位 ID + RTR 位 + IDE 位 + r0 保留位

    IDE=0 代表标准帧，ID总长度11位，仲裁段构成：11 位 ID  +  RTR  +  IDE (0)  +  r0；IDE = 1代表扩展帧，ID总长度29位（11 位基础 ID + 18 位扩展 ID），仲裁段构成：11 位基础 ID + SRR + IDE (1) + 18 位扩展 ID + RTR + r1 + r0

   RTR=0 代表数据帧，发送数据；RTR=1 代表远程帧，请求别的节点发送数据，无数据段

3. 控制段：DLC（4 位），表示后面数据字节长度，范围 0~8

4. 数据段：0~8 字节有效数据

5. CRC 段：15 位 CRC 序列 + 1 位 CRC 界定符

6. ACK 段：ACK 槽 + ACK 界定符；发送方发隐性 1，接收正确就拉成显性 0 应答

7. EOF（帧结束）：7 个隐性 1，标记一帧结束

![image-20261203114325132](stm32c8t6%E5%AD%A6%E4%B9%A0.assets/image-20261203114325132-17962694080601.png)

1. CAN 活动内核：CAN 协议核心，负责解码、仲裁、CRC、错误处理、位时序，是 CAN 的大脑。

2. 发送邮箱（主 CAN1、从 CAN2 各自都有 3 个发送邮箱） CPU 把要发的报文放进邮箱，内核自动参与总线仲裁、发送；邮箱有空，才可以放新报文。

3. 接收 FIFO（每个 CAN 有 FIFO0、FIFO1，深度 3） 报文通过过滤器之后，存入 FIFO，先进先出；满了会溢出、报过载。

4. 验收过滤器（0~27 一共 28 个过滤器，CAN1、CAN2 共用这一组过滤器）  两种模式：掩码模式（屏蔽位，一组 ID 批量匹配）、列表模式（精确匹配固定 ID）。 

   过滤不通过的报文直接丢弃，不会进 FIFO。

5. 从 CAN2 内核，和 CAN1 结构一样，但是**过滤器是共用 CAN1 的**，这是 STM32 的特点。

#### 工作流程

1. 硬件接线 单片机 CAN_TX → 收发器 TXD 单片机 CAN_RX → 收发器 RXD 收发器的 CANH、CANL 接 CAN 总线，总线两端需要 120Ω 终端电阻
2. GPIO 初始化 CAN_RX（RXD）：复用上拉输入 CAN_TX（TXD）：复用推挽输出
3. CAN 外设初始化 配置 CAN 工作模式（正常模式 / 环回自测模式）、波特率、中断优先级，开启接收中断
4. 配置 CAN 过滤器（验收过滤） 设置过滤 ID、掩码，选择掩码模式 / 列表模式，分配到 FIFO0 或者 FIFO1；过滤掉不需要的报文，减少 CPU 负担
5. 填充发送报文结构体 填入：ID、IDE、RTR、DLC、数据段（0~8 字节）
6. 调用 HAL 库发送函数，把报文写入发送邮箱，硬件自动仲裁发送
7. 接收中断服务函数 触发接收中断后，从**接收 FIFO**读取报文，存到接收结构体
8. 业务代码读取接收结构体里面的 ID、数据，读完之后清空接收结构体，方便接收下一包数据

