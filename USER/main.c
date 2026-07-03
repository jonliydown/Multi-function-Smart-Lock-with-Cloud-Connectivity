/****************************************************************
*名    称:基于LVGL与FreeRTOS实现的智能门锁
*作    者:jonliydown
*创建日期:2025/7/5
*知 识 点:
	1.FSMC方式驱动tft屏显示
	2.支持触摸控制
	3.添加实时操作系统
	
*说  明:
	1.tft屏的驱动芯片为ILI9341
	2.使用-O2有效较少代码体积；使用-O3会提高一点帧率，但会增加代码体积
	
*注  意:
	1.lv_conf.h
	（1）使用DMA时注意16位色高低字节交换，设置宏 LV_COLOR_16_SWAP 1
	（2）颜色深度为16色，设置宏 LV_COLOR_DEPTH 16
	（3）LVGL内存大小48Kbytes，设置宏LV_MEM_SIZE (48 * 1024U)
	（4）帧率，设置 LV_DISP_DEF_REFR_PERIOD
	（5）触摸灵敏度，设置 LV_INDEV_DEF_READ_PERIOD
	（6）实时显示帧率，设置 LV_USE_PERF_MONITOR 1
	（7）默认字体，设置 LV_FONT_DEFAULT &lv_font_montserrat_14
	     字体小点，代码体积随之减小
*****************************************************************/
#include "includes.h"

#define BIT_0 (1<<0)
#define BIT_1 (1<<1)
#define BIT_2 (1<<2)
#define BIT_3 (1<<3)
#define BIT_4 (1<<4)
#define BIT_5 (1<<5)
#define BIT_6 (1<<6)
#define BIT_7 (1<<7)

GPIO_InitTypeDef GPIO_InitStructure;
NVIC_InitTypeDef NVIC_InitStructure;
SPI_InitTypeDef SPI_InitStructure;

// 创建6个密码输入框
lv_obj_t *password_boxes[6];

// 创建2个指纹ID输入框
lv_obj_t *id_box1;
lv_obj_t *id_box2;
lv_obj_t *id_box3;
lv_obj_t *id_box4;

// 声明图像资源
LV_IMG_DECLARE(image_keyboard);
LV_IMG_DECLARE(image_rfid);
LV_IMG_DECLARE(image_fingerprint);
LV_IMG_DECLARE(image_telphone);

// 声明一个自定义的 TTF 字体
LV_FONT_DECLARE(my_font);

// 界面函数
void door_lock_ui(void);
void password_unlock_ui(void);
void fingerprint_unlock_ui(void);
void enroll_fingerprint_ui(void);
void delete_fingerprint_ui(void);
void card_unlock_ui(void);
void password_modify_ui(void);
void enroll_card_ui(void);
void deletel_card_ui(void);
void phone_unlock_ui(void);

// 弹窗函数
void show_message_box(const char *message);

// 按钮回调函数
static void password_unlock_cb(lv_event_t *e);
static void fingerprint_unlock_cb(lv_event_t *e);
static void card_unlock_cb(lv_event_t *e);
static void phone_unlock_cb(lv_event_t *e);
static void change_password_cb(lv_event_t *e);
static void enroll_fingerprint_cb(lv_event_t *e);
static void enroll_card_cb(lv_event_t *e);
static void delete_fingerprint_cb(lv_event_t *e);
static void delete_card_cb(lv_event_t *e);
static void msgbox_close_cb(lv_event_t *e);
static void return_cb(lv_event_t *e);

/* 任务句柄 */
TaskHandle_t app_task_init_handle 		 = NULL;
TaskHandle_t app_task_lvgl_handle		 = NULL;
static TaskHandle_t app_task1_Handle;
static TaskHandle_t app_task2_Handle;
static TaskHandle_t app_task3_Handle;
static TaskHandle_t app_task4_Handle;
static TaskHandle_t app_task5_Handle;
static TaskHandle_t app_task6_Handle;
static TaskHandle_t app_task7_Handle;
static TaskHandle_t app_task8_Handle;
static TaskHandle_t app_task9_Handle;
static TaskHandle_t app_task10_Handle;
static TaskHandle_t app_task11_Handle;
static TaskHandle_t app_task12_Handle;

/* 任务函数*/
static void app_task_init(void *pvParameters);				//任务创建及初始化
static void app_task_lvgl(void *pvParameters);				//lvgl任务
static void app_task1( void * pvParameters );				//超声波模块任务
static void app_task2( void * pvParameters );				//按键密码模块任务
static void app_task3( void * pvParameters );				//rfid刷卡模块任务
static void app_task4( void * pvParameters );				//sg90解锁模块任务
static void app_task5( void * pvParameters );				//指纹解锁模块任务
static void app_task6( void * pvParameters );				//指纹注册模块任务
static void app_task7( void * pvParameters );				//指纹删除模块任务
static void app_task8( void * pvParameters );				//密码修改模块任务
static void app_task9( void * pvParameters );				//ID卡录入模块任务
static void app_task10( void * pvParameters );				//ID卡删除模块任务
static void app_task11( void * pvParameters );				//手机开锁任务
static void app_task12( void * pvParameters );				//esp8266联网模块任务


// 二值信号量
static SemaphoreHandle_t  ss_keyboard_binary_sem_handle;
static SemaphoreHandle_t  ss_modify_passwd_binary_sem_handle;
static SemaphoreHandle_t  ss_rfid_binary_sem_handle;
static SemaphoreHandle_t  ss_fingerprint_unlock_sem_handle;
static SemaphoreHandle_t  ss_enroll_fingerprint_sem_handle;
static SemaphoreHandle_t  ss_opensock_binary_sem_handle;
static SemaphoreHandle_t  ss_Fingerprint_Registration_binary_sem_handle;
static SemaphoreHandle_t  ss_delete_fingerprint_binary_sem_handle;
static SemaphoreHandle_t  ss_enroll_card_binary_sem_handle;
static SemaphoreHandle_t  ss_delete_card_binary_sem_handle;
static SemaphoreHandle_t  ss_phone_unlock_binary_sem_handle;

// 事件标志组
static EventGroupHandle_t hc_sr_04_event_group_handle;

// 智能门锁变量
int8_t ss_flag = 0;
int8_t error_flag = 0;
int8_t card_number_enroll_flag = 0;
int8_t card_number_delete_flag = 0;
int8_t task_stop_flag = 0;
//记录当前卡号总数
u8 card_numberbuf_sum = 1;
//初始卡号
u8 my_card_numberbuf[5] = {73, 215, 206, 6, 86};
//所有卡号
u8 all_card_numberbuf[8][5] = {{73, 215, 206, 6, 86},{0},{0},{0},{0},{0},{0}};
//联网全局变量声明
extern int esp8266_transparent_transmission_sta;
extern volatile uint8_t u3_recvbuf[RX3_BUF_SIZE];

// 主函数
int main(void)
{
	/* 设置系统中断优先级分组4 */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

	/* 系统定时器中断频率为configTICK_RATE_HZ */
	SysTick_Config(SystemCoreClock / configTICK_RATE_HZ);

	/*创建信号量进行同步操作*/
	ss_keyboard_binary_sem_handle 						= xSemaphoreCreateBinary();
	ss_rfid_binary_sem_handle	  						= xSemaphoreCreateBinary();
	ss_opensock_binary_sem_handle 						= xSemaphoreCreateBinary();
	ss_fingerprint_unlock_sem_handle   					= xSemaphoreCreateBinary();
	ss_Fingerprint_Registration_binary_sem_handle   	= xSemaphoreCreateBinary();
	ss_modify_passwd_binary_sem_handle					= xSemaphoreCreateBinary();
	ss_delete_fingerprint_binary_sem_handle				= xSemaphoreCreateBinary();
	ss_enroll_card_binary_sem_handle					= xSemaphoreCreateBinary();
	ss_delete_card_binary_sem_handle					= xSemaphoreCreateBinary();
	ss_phone_unlock_binary_sem_handle					= xSemaphoreCreateBinary();
	
	/*创建事件标志组进行同步操作*/
	hc_sr_04_event_group_handle = xEventGroupCreate();
	
	/* 创建app_task_init任务 */
	xTaskCreate((TaskFunction_t)app_task_init,			/* 任务入口函数 */
				(const char *)"app_task_init",			/* 任务名字 */
				(uint16_t)512,							/* 任务栈大小 */
				(void *)NULL,							/* 任务入口函数参数 */
				(UBaseType_t)5,							/* 任务的优先级 */
				(TaskHandle_t *)&app_task_init_handle); /* 任务控制块指针 */
	/* 开启任务调度 */
	vTaskStartScheduler();
}

static void app_task_init(void *pvParameters)
{
	BaseType_t xReturned;

	BUZZER_Init();
	
	// 串口1初始化波特率为115200bps
	usart1_init(115200);

	// 串口延迟一会，确保芯片内部完成全部初始化,printf无乱码输出
	delay_ms(1000);

	printf("\r\n This is smart sock by jonliydown\r\n");

	// 初始化lvgl
	lv_init();

	// 初始化lvgl底层屏幕驱动
	lv_port_disp_init();

	// lvgl输入接口初始化
	lv_port_indev_init();

	// 初始化lvgl demo
	//lv_demo_widgets();
	door_lock_ui();
	
	// 定时器3初始化
	//tim3_init();

	/* 创建app_task_lvgl任务 */
	xTaskCreate((TaskFunction_t)app_task_lvgl,			/* 任务入口函数 */
				(const char *)"app_task_lvgl",			/* 任务名字 */
				(uint16_t)512,							/* 任务栈大小 */
				(void *)NULL,							/* 任务入口函数参数 */
				(UBaseType_t)7,							/* 任务的优先级 */
				(TaskHandle_t *)&app_task_lvgl_handle); /* 任务控制块指针 */

	//超声波模块任务
	xReturned = xTaskCreate(
								app_task1,       	// 任务接口函数
								"app_task1",     	// 任务名字
								512,      			// 任务堆栈的大小(注意：这个大小指字(4字节)，而非字节)
								NULL,    			// 传递给任务的参数
								3,					// 任务创建时的优先等级(注意：优先级数字越小表示任务优先级越低(跟stm32相反)、优先级默认上限为(configMAX_PRIORITY - 1))
								&app_task1_Handle 	// 任务控制块指针
							); 
				
	if( xReturned == pdPASS )
    {
		printf("app_task1 create success!\r\n");
    }
	
	//按键密码模块任务
	xReturned = xTaskCreate(app_task2, "app_task2", 256,  NULL,  3,	&app_task2_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task2 create success!\r\n");
    }
	
	//rfid刷卡模块任务
	xReturned = xTaskCreate(app_task3, "app_task3", 256,  NULL,  4,	&app_task3_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task3 create success!\r\n");
    }
	
	//sg90模块任务
    xReturned = xTaskCreate(app_task4, "app_task4", 256,  NULL,  4,	&app_task4_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task4 create success!\r\n");
    }
	
	//指纹解锁模块任务
	xReturned = xTaskCreate(app_task5, "app_task5", 256,  NULL,  4,	&app_task5_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task5 create success!\r\n");
    }
	
	//指纹注册模块任务
    xReturned = xTaskCreate(app_task6, "app_task6", 256,  NULL,  4,	&app_task6_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task6 create success!\r\n");
    }
	
	//指纹删除模块任务
	xReturned = xTaskCreate(app_task7, "app_task7", 256,  NULL,  4,	&app_task7_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task7 create success!\r\n");
    }
	
	//密码修改模块任务
	xReturned = xTaskCreate(app_task8, "app_task8", 256,  NULL,  4,	&app_task8_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task8 create success!\r\n");
    }
	
	//ID卡录入模块任务
	xReturned = xTaskCreate(app_task9, "app_task9", 256,  NULL,  4,	&app_task9_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task9 create success!\r\n");
    }
	
	//ID卡删除模块任务
	xReturned = xTaskCreate(app_task10, "app_task10", 256, NULL, 4,&app_task10_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task10 create success!\r\n");
    }
	
	//手机开锁任务
	xReturned = xTaskCreate(app_task11, "app_task11", 256, NULL, 3,&app_task11_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task11 create success!\r\n");
    }
	
	//esp8266联网模块任务
	xReturned = xTaskCreate(app_task12, "app_task12", 256, NULL, 5,&app_task12_Handle);     
    if( xReturned == pdPASS )
    {
		printf("app_task12 create success!\r\n");
    }
	
	vTaskDelete(NULL);
}


/**
 * @brief 定期检查与执行lvgl所有已注册的周期性任务
 * @param pvParameters:创建任务时传递的参数
 * @retval 无
 */
static void app_task_lvgl(void *pvParameters)
{
	for (;;)
	{

		//定期检查与执行lvgl所有已注册的周期性任务(诸如界面元素动画更新、定时数据刷新、系统状态监测等操作)
		lv_task_handler();

        //睡眠5个时钟节拍
        vTaskDelay(5);
	}
}



// 每隔一段时间会执行此函数功能(钩子函数)
// 滴答钩子是一种机制，允许用户在每次 FreeRTOS 的滴答中断（tick interrupt）发生时执行特定的代码
void vApplicationTickHook(void)
{
	lv_tick_inc(1); // 告诉 LVGL 已经过去了 1 毫秒
}

/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook(void)
{
	/* vApplicationMallocFailedHook() will only be called if
	configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h.  It is a hook
	function that will get called if a call to pvPortMalloc() fails.
	pvPortMalloc() is called internally by the kernel whenever a task, queue,
	timer or semaphore is created.  It is also called by various parts of the
	demo application.  If heap_1.c or heap_2.c are used, then the size of the
	heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
	FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
	to query the size of free heap space that remains (although it does not
	provide information on how the remaining heap might be fragmented). */
	taskDISABLE_INTERRUPTS();
	for (;;)
		;
}
/*-----------------------------------------------------------*/

void vApplicationIdleHook(void)
{
	/* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
	to 1 in FreeRTOSConfig.h.  It will be called on each iteration of the idle
	task.  It is essential that code added to this hook function never attempts
	to block in any way (for example, call xQueueReceive() with a block time
	specified, or call vTaskDelay()).  If the application makes use of the
	vTaskDelete() API function (as this demo application does) then it is also
	important that vApplicationIdleHook() is permitted to return to its calling
	function, because it is the responsibility of the idle task to clean up
	memory allocated by the kernel to any task that has since been deleted. */
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook(TaskHandle_t pxTask, char *pcTaskName)
{
	(void)pcTaskName;
	(void)pxTask;

	/* Run time stack overflow checking is performed if
	configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  This hook
	function is called if a stack overflow is detected. */
	taskDISABLE_INTERRUPTS();
	for (;;)
		;
}

/**
  * @brief  任务1函数实现
  * @note   超声波
  * @param  None 
  * @retval None
  */
static void app_task1( void * pvParameters )
{
	float hc_sr04_dis = 0;
	HC_SR04_Init();												// 超声波模块初始化	
    DELAY_MyNms(2000);
	
	for( ;; )		
    {
		xEventGroupWaitBits(hc_sr_04_event_group_handle, BIT_0, pdFALSE, pdFALSE, portMAX_DELAY);
		
		hc_sr04_dis = HC_SR04_GetDis(3.5);
		if((hc_sr04_dis>20) && (hc_sr04_dis<4000))				// 测量距离	
		{
			printf("hc_sr04_dis == %0.2fmm\r\n", hc_sr04_dis);
			if( hc_sr04_dis < 100)								// 判断门口是否有人，有人的话，触发开锁机制
			{
				ESP8266_BemFaYun_Tcp_Publish(BEMFAYUN_SIYAO, "2cz4qilkS004", "有人来了");
				printf("已触发开锁机制\r\n");	
			}
		}

		vTaskDelay(500);		
    }
}

/**
  * @brief  任务2函数实现
  * @note   按键密码
  * @param  None 
  * @retval None
  */
static void app_task2( void * pvParameters )
{
	
	//KEY_Init();
	
	// 2、输入按键密码并判断
	for( ;; )		// 相当于while(1)死循环
    {
		// 等待信号量
		xSemaphoreTake(ss_keyboard_binary_sem_handle, portMAX_DELAY);
		
		key_board_init();
		
		printf("请输入密码\r\n");
		
		// a、输入密码
		PassWord_InPut();
		
		// b、判断密码是否正确	
		if(ss_flag == 1)					// 正确就开启门锁
		{
			ss_flag = 0;
			xSemaphoreGive(ss_opensock_binary_sem_handle);
		}
		else
		{
			door_lock_ui();
			show_message_box("密码错误，请重试");
			BUZZER_WarnVoice(100, 3);
		}
		
		vTaskDelay(250);		
	}
}

/**
  * @brief  任务3函数实现
  * @note   rfid
  * @param  None 
  * @retval None
  */
static void app_task3( void * pvParameters )
{
	for( ;; )		// 相当于while(1)死循环
    {
		// 等待信号量
		xSemaphoreTake(ss_rfid_binary_sem_handle, portMAX_DELAY);
		
		printf("请刷卡\r\n");
	
		MFRC522_Initializtion();			// 初始化MFRC522
		
		while(1)
		{
			if(ss_flag == 1 || error_flag == 1)
			{
								
				if(ss_flag == 1)					
				{	
					ss_flag = 0;
					printf("33333333\r\n");
					xSemaphoreGive(ss_opensock_binary_sem_handle);
					printf("xxxxxxxx\r\n");
					break;
				}
				
				if(error_flag == 1)
				{
					door_lock_ui();
					show_message_box("卡号错误，请重试");
					error_flag = 0;
					break;
				}

			}
			SPI_MFRC522Test();				// 刷卡并判断
		}
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务4函数实现
  * @note   开锁
  * @param  None 
  * @retval None
  */
static void app_task4( void * pvParameters )
{
	uint8_t i = 0;

	for( ;; )		// 相当于while(1)死循环
    {
		// 等待信号量
		xSemaphoreTake(ss_opensock_binary_sem_handle, portMAX_DELAY);
		
		printf("yyyyyyyyyy");
		
		sg_init();
		pwm_init();
		
		sg_angle(180);
		printf("开锁成功\r\n");
		
		show_message_box("解锁成功，欢迎回家");
		
		printf("qqqqqqqqqq");
		
		door_lock_ui();
		
		ESP8266_BemFaYun_Tcp_Publish(BEMFAYUN_SIYAO, "7mvxVcRxM006", "注意，门被打开了！");
		
		delay_ms(3000);
		
		sg_angle(0);
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务5函数实现
  * @note   指纹解锁
  * @param  None 
  * @retval None
  */
static void app_task5( void * pvParameters )
{

	for( ;; )		// 相当于while(1)死循环
    {
		// 等待信号量
		xSemaphoreTake(ss_fingerprint_unlock_sem_handle, portMAX_DELAY);
		
		printf("请刷指纹\r\n");
		
		// 1、刷指纹
		usart2_init(42,usart2_baund);					//初始化串口2,用于与指纹模块通讯
		PS_StaGPIO_Init();								//初始化FR读状态引脚
	
		press_FR();		//3、刷指纹
		
		// 2、判断指纹是否正确				
		if(ss_flag == 1)					// 正确就开启门锁
		{
			printf("55555555\r\n");
			xSemaphoreGive(ss_opensock_binary_sem_handle);
			printf("xxxxxxxx\r\n");
			ss_flag = 0;
		}
		else
		{
			door_lock_ui();
			show_message_box("指纹错误，请重试");
			BUZZER_WarnVoice(100, 3);
		}
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务6函数实现
  * @note   指纹注册
  * @param  None 
  * @retval None
  */
static void app_task6( void * pvParameters )
{
	int8_t flag;
	
	int8_t i = 0;

	uint8_t ID;
	
	int8_t ret;
	
	char buf[2] = {' ','\0'};
	
	char str[3] = {' ',' ','\0'};
	
	char ch;
	
	for( ;; )		// 相当于while(1)死循环
    {
		xSemaphoreTake(ss_Fingerprint_Registration_binary_sem_handle, portMAX_DELAY);
		
		key_board_init();
		
		//先输入原密码进行判断
		ret = PassWord_InPut();
		ss_flag = 0;
		
		//密码错误则返回主界面重新操作
		if(ret == -1)
		{
			door_lock_ui();
			show_message_box("密码错误，请重试");
		}
		
		if(ret == 0)
		{
			// 跳转到指纹录入界面
			enroll_fingerprint_ui();
			show_message_box("密码正确，请录入指纹，先输入指纹ID(0~99)");
			
			while(1)
			{
				ch = get_key_board();
				if(ch == '#')
				{
					if(i == 2)
					{
						break;
					}
									
				}
				
				else
				{
					if(i == 2)
					{
						continue;
					}
					
					if(ch == 'N'||ch == '*'||ch == 'A'||ch == 'B'||ch == 'C'||ch == 'D')
					{
						if(ch == '*')
						{
							lv_label_set_text(id_box1," ");
							lv_label_set_text(id_box2," ");
							i = 0;
						}
						continue;
					}
					
					str[i] = ch;
					
					sprintf(buf,"%c",ch);
					if(i == 0)
					{
						lv_label_set_text(id_box1,buf);
					}
					if(i == 1)
					{
						lv_label_set_text(id_box2,buf);
					}
					ch = ' ';
					i++;
					
				}
				
			}
			
			i = 0;
			
			ID = (uint8_t)atoi(str);
			
			printf("ID:%d\r\n",ID);
			
			show_message_box("正在进行指纹录入");
			
			usart2_init(42,usart2_baund);		//初始化串口2,用于与指纹模块通讯
			PS_StaGPIO_Init();					//初始化FR读状态引脚
			
			flag = Add_FR(ID);					//录指纹
			
			if(flag == 0)
			{
				door_lock_ui();
				show_message_box("指纹录入成功");
			}
			else if(flag == -1)
			{
				door_lock_ui();
				show_message_box("指纹录入失败，请重试");
			}
		}
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务7函数实现
  * @note   指纹删除
  * @param  None 
  * @retval None
  */
static void app_task7( void * pvParameters )
{
	int8_t flag;
	
	int8_t i = 0;

	int8_t ret;
	
	uint8_t ID;
	
	char buf[2] = {' ','\0'};
	
	char str[3] = {' ',' ','\0'};
	
	char ch;
	
	for( ;; )		// 相当于while(1)死循环
    {
		xSemaphoreTake(ss_delete_fingerprint_binary_sem_handle, portMAX_DELAY);
		
		key_board_init();
		
		//先输入原密码进行判断
		ret = PassWord_InPut();
		ss_flag = 0;
		//密码错误则返回主界面重新操作
		if(ret == -1)
		{
			door_lock_ui();
			show_message_box("密码错误，请重试");
		}
		
		if(ret == 0)
		{
			// 跳转到指纹删除界面
			delete_fingerprint_ui();
			show_message_box("密码正确，请删除指纹，先输入要删除的指纹ID(0~99)");
			while(1)
			{
				ch = get_key_board();
				if(ch == '#')
				{
					if(i == 2)
					{
						break;
					}
			
				}
				
				else
				{
					if(i == 2)
					{
						continue;
					}
					
					if(ch == 'N'||ch == '*'||ch == 'A'||ch == 'B'||ch == 'C'||ch == 'D')
					{
						if(ch == '*')
						{
							lv_label_set_text(id_box3," ");
							lv_label_set_text(id_box4," ");
							i = 0;
						}
						continue;
					}
					
					str[i] = ch;
					
					sprintf(buf,"%c",ch);
					if(i == 0)
					{
						lv_label_set_text(id_box3,buf);
					}
					if(i == 1)
					{
						lv_label_set_text(id_box4,buf);
					}
					
					ch = ' ';
					i++;			
				}
				
			}
			
			i = 0;
				
			ID = (uint8_t)atoi(str);
			
			printf("ID:%d\r\n",ID);
			
			show_message_box("正在进行指纹删除");		
			
			usart2_init(42,usart2_baund);					//初始化串口2,用于与指纹模块通讯
			PS_StaGPIO_Init();								//初始化FR读状态引脚
			
			flag = Del_FR(ID);								//删除指纹
		
			if(flag == 0)
			{
				door_lock_ui();
				show_message_box("指纹删除成功");
			}
			else if(flag == -1)
			{
				door_lock_ui();
				show_message_box("指纹删除失败，请重试");
			}
		}
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务8函数实现
  * @note   修改密码
  * @param  None 
  * @retval None
  */
static void app_task8( void * pvParameters )
{
	int8_t ret = 0;
	
	for( ;; )		// 相当于while(1)死循环
    {
		xSemaphoreTake(ss_modify_passwd_binary_sem_handle, portMAX_DELAY);
		
		key_board_init();
		
		//先输入原密码进行判断
		ret = PassWord_InPut();
		ss_flag = 0;
		//密码错误则返回主界面重新操作
		if(ret == -1)
		{
			door_lock_ui();
			show_message_box("密码错误，密码修改失败，请重试");
		}
		
		//密码正确则进行修改操作
		if(ret == 0)
		{
			show_message_box("密码正确，请输入新密码");
			ret = PassWord_Modify();
			if(ret == 0)
			{
				door_lock_ui();
				show_message_box("密码修改成功");
			}
			else
			{
				door_lock_ui();
				show_message_box("密码修改失败");
			}
		}
	
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务9函数实现
  * @note   ID卡录入
  * @param  None 
  * @retval None
  */
static void app_task9(void * pvParameters)
{
	int8_t ret;
	
	for( ;; )		// 相当于while(1)死循环
    {
		xSemaphoreTake(ss_enroll_card_binary_sem_handle, portMAX_DELAY);
		
		key_board_init();
		
		//先输入原密码进行判断
		ret = PassWord_InPut();
		ss_flag = 0;
		
		//密码错误则返回主界面重新操作
		if(ret == -1)
		{
			door_lock_ui();
			show_message_box("密码错误，请重试");
		}
		
		if(ret == 0)
		{
			MFRC522_Initializtion();			// 初始化MFRC522
			// 跳转到卡号录入界面
			enroll_card_ui();
			show_message_box("密码正确，请刷卡录入卡号");
			
			while(card_number_enroll_flag != 1)
			{
				SPI_MFRC522_Enroll();
			}
			
			card_number_enroll_flag = 0;
			
			door_lock_ui();
			show_message_box("录入卡号成功");
		}
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务10函数实现
  * @note   ID卡号删除
  * @param  None 
  * @retval None
  */
static void app_task10(void * pvParameters)
{
	int8_t ret;

	for( ;; )		// 相当于while(1)死循环
    {
		xSemaphoreTake(ss_delete_card_binary_sem_handle, portMAX_DELAY);
		
		key_board_init();
		
		//先输入原密码进行判断
		ret = PassWord_InPut();
		ss_flag = 0;
		
		//密码错误则返回主界面重新操作
		if(ret == -1)
		{
			door_lock_ui();
			show_message_box("密码错误，请重试");
		}
		
		if(ret == 0)
		{
			MFRC522_Initializtion();			// 初始化MFRC522
			
			deletel_card_ui();
			show_message_box("密码正确，请刷卡删除卡号");
			
			while(card_number_delete_flag != 1)
			{
				SPI_MFRC522_delete();
			}
			
			card_number_delete_flag = 0;
			
			door_lock_ui();
			show_message_box("删除卡号成功");
		}
		
		vTaskDelay(500);		
    }
}

/**
  * @brief  任务11函数实现
  * @note   手机开锁
  * @param  None 
  * @retval None
  */
static void app_task11(void * pvParameters)
{
	for( ;; )		// 相当于while(1)死循环
    {
		//xSemaphoreTake(ss_phone_unlock_binary_sem_handle, portMAX_DELAY);
		
//		vTaskSuspend(app_task2_Handle);
		
//		while(1)
//		{
			if( strstr((const char*)u3_recvbuf, "on")&&strstr((const char*)u3_recvbuf, "7mvxVcRxM006"))
			{
				xSemaphoreGive(ss_opensock_binary_sem_handle);
				//vTaskResume(app_task2_Handle);
//				break;
			}
//		}
		
		vTaskDelay(1);		
    }		
}

/**
  * @brief  任务12函数实现
  * @note   esp8266联网
  * @param  None 
  * @retval None
  */
static void app_task12(void * pvParameters)
{
	TIMER3_Init();
	ESP8266_Init(115200);									// ESP8266模块初始化
	delay_ms(1000);
	
	show_message_box("系统联网中，请稍候...");
	
	printf("This is ESP8266模块 test\r\n");			

	// 二、外设功能具现化区域
	// 1、使得你的ESP8266模块连接热点，能够上网
	printf("##### ESP8266模块连接网络中 #####\r\n");
	while(ESP8266_OnLineInit() != 0)
	{
		printf("ESP8266模块连接网络中.......\r\n\r\n");
		delay_ms(1000);
	}
	printf("##### ESP8266模块连接网络成功 #####\r\n");
	
	
	// 2、连接巴法云服务器，并向其订阅主题
	ESP8266_BemFaYun_Tcp_Connect();
	printf("##### 连接巴法云服务器成功 #####\r\n");
	ESP8266_BemFaYun_Tcp_Subscribe(BEMFAYUN_SIYAO, "7mvxVcRxM006");		//门
	
	
	show_message_box("联网成功，欢迎使用智能门锁");
	
	xEventGroupSetBits(hc_sr_04_event_group_handle,  BIT_0);
	
	vTaskDelete(NULL);		
}

/*********************************lvgl相关函数定义**********************************/
// 智能门锁界面函数
void door_lock_ui(void)
{
	// 清空当前屏幕
    lv_obj_clean(lv_scr_act());
	
    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "智能门锁");
    lv_obj_set_width(title, 300);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -100);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(title, &my_font, 0);

    // 定义按钮文本
    const char *button_texts[9] = {
        "密码开锁", "指纹开锁", "刷卡开锁",
        "手机开锁", "修改密码", "录入指纹",
        "录入卡号", "删除指纹", "删除卡号"
    };

    // 创建3x3按钮网格
    lv_obj_t *buttons[9];
    int row, col;
    for(row = 0; row < 3; row++) {
        for(col = 0; col < 3; col++) {
            int index = row * 3 + col;
            // 创建按钮
            buttons[index] = lv_btn_create(lv_scr_act());

            // 设置按钮大小
            lv_obj_set_width(buttons[index], 95);
            lv_obj_set_height(buttons[index], 45);

            // 设置按钮样式
            lv_obj_set_style_bg_color(buttons[index], lv_color_hex(0x3498db), 0);
            lv_obj_set_style_text_color(buttons[index], lv_color_hex(0xffffff), 0);

            // 对齐按钮
            lv_obj_align(buttons[index], LV_ALIGN_CENTER, -105 + col * 105, -40 + row * 55);

            // 创建按钮标签
            lv_obj_t *label = lv_label_create(buttons[index]);
            lv_obj_set_style_text_font(label, &my_font, 0);
            lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
            lv_label_set_text(label, button_texts[index]);
            lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

            // 绑定事件回调函数
            switch(index) {
                case 0:
                    lv_obj_add_event_cb(buttons[index], password_unlock_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 1:
                    lv_obj_add_event_cb(buttons[index], fingerprint_unlock_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 2:
                    lv_obj_add_event_cb(buttons[index], card_unlock_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 3:
                    lv_obj_add_event_cb(buttons[index], phone_unlock_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 4:
                    lv_obj_add_event_cb(buttons[index], change_password_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 5:
                    lv_obj_add_event_cb(buttons[index], enroll_fingerprint_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 6:
                    lv_obj_add_event_cb(buttons[index], enroll_card_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 7:
                    lv_obj_add_event_cb(buttons[index], delete_fingerprint_cb, LV_EVENT_CLICKED, NULL);
                    break;
                case 8:
                    lv_obj_add_event_cb(buttons[index], delete_card_cb, LV_EVENT_CLICKED, NULL);
                    break;
            }
        }
    }
}

// 密码解锁界面函数
void password_unlock_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "密码开锁界面");
    lv_obj_set_width(title, 200);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -100);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签（无蓝色边框）
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在密码键盘区域输入密码");
    lv_obj_set_width(hint, 220);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -60);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    // 移除蓝色边框

    int i;
    for(i = 0; i < 6; i++) {
        password_boxes[i] = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_font(password_boxes[i], &my_font, 0);
        lv_label_set_text(password_boxes[i], "");
        lv_obj_set_width(password_boxes[i], 30);
        lv_obj_set_height(password_boxes[i], 30);
        lv_obj_set_style_border_width(password_boxes[i], 2, 0);
        lv_obj_set_style_border_color(password_boxes[i], lv_color_hex(0x000000), 0);
        lv_obj_set_style_text_align(password_boxes[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(password_boxes[i], LV_ALIGN_CENTER, -85 + i * 30, -10);
    }

    // 创建密码键盘图片显示区域
    lv_obj_t *keypad_image = lv_img_create(lv_scr_act());
	lv_img_set_src(keypad_image, &image_keyboard);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(keypad_image, 100);
    lv_obj_set_height(keypad_image, 100);
    // 对齐到屏幕中心下方，底部往下移一点
    lv_obj_align(keypad_image, LV_ALIGN_CENTER, 0, 60);
    // 这里可以通过 lv_img_set_src 函数设置密码键盘图片
    // 例如: lv_img_set_src(keypad_image, "S:/path/to/keypad_image.png");
    // 目前设置为纯色背景，作为图片占位符
//    lv_obj_set_style_bg_color(keypad_image, lv_color_hex(0xf0f0f0), 0);
//    lv_obj_set_style_border_width(keypad_image, 1, 0);
//    lv_obj_set_style_border_color(keypad_image, lv_color_hex(0xcccccc), 0);
	
	// 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 密码修改界面函数
void password_modify_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "密码修改界面");
    lv_obj_set_width(title, 200);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -100);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签（无蓝色边框）
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在密码键盘区域按提示进行操作");
    lv_obj_set_width(hint, 220);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -60);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    // 移除蓝色边框

    int i;
    for(i = 0; i < 6; i++) {
        password_boxes[i] = lv_label_create(lv_scr_act());
        lv_obj_set_style_text_font(password_boxes[i], &my_font, 0);
        lv_label_set_text(password_boxes[i], "");
        lv_obj_set_width(password_boxes[i], 30);
        lv_obj_set_height(password_boxes[i], 30);
        lv_obj_set_style_border_width(password_boxes[i], 2, 0);
        lv_obj_set_style_border_color(password_boxes[i], lv_color_hex(0x000000), 0);
        lv_obj_set_style_text_align(password_boxes[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(password_boxes[i], LV_ALIGN_CENTER, -85 + i * 30, -10);
    }

    // 创建密码键盘图片显示区域
    lv_obj_t *keypad_image = lv_img_create(lv_scr_act());
	lv_img_set_src(keypad_image, &image_keyboard);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(keypad_image, 100);
    lv_obj_set_height(keypad_image, 100);
    // 对齐到屏幕中心下方，底部往下移一点
    lv_obj_align(keypad_image, LV_ALIGN_CENTER, 0, 60);
    // 这里可以通过 lv_img_set_src 函数设置密码键盘图片
    // 例如: lv_img_set_src(keypad_image, "S:/path/to/keypad_image.png");
    // 目前设置为纯色背景，作为图片占位符
//    lv_obj_set_style_bg_color(keypad_image, lv_color_hex(0xf0f0f0), 0);
//    lv_obj_set_style_border_width(keypad_image, 1, 0);
//    lv_obj_set_style_border_color(keypad_image, lv_color_hex(0xcccccc), 0);
	
	// 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 指纹解锁界面函数
void fingerprint_unlock_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行指纹开锁");
    lv_obj_set_width(title, 250);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在指定区域进行刷指纹操作");
    lv_obj_set_width(hint, 250);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -40);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

    // 创建指纹图像
    lv_obj_t *fingerprint_image = lv_img_create(lv_scr_act());
	lv_img_set_src(fingerprint_image, &image_fingerprint);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(fingerprint_image, 100);
    lv_obj_set_height(fingerprint_image, 100);
	lv_obj_align(fingerprint_image, LV_ALIGN_CENTER, 0, 50);
	
	// 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 录入指纹界面函数
void enroll_fingerprint_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行指纹录入操作");
    lv_obj_set_width(title, 300);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -100);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在指定区域进行指纹录入操作");
    lv_obj_set_width(hint, 300);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

    // 创建指纹ID标签
    lv_obj_t *id_label = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(id_label, &my_font, 0);
    lv_label_set_text(id_label, "指纹ID");
    lv_obj_set_width(id_label, 100);
    lv_obj_align(id_label, LV_ALIGN_CENTER, -90, -40);
    lv_obj_set_style_text_align(id_label, LV_TEXT_ALIGN_RIGHT, 0);

    // 创建两个指纹ID输入框
    id_box1 = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(id_box1, &my_font, 0);
    lv_label_set_text(id_box1, "");
    lv_obj_set_width(id_box1, 30);
    lv_obj_set_height(id_box1, 30);
    lv_obj_set_style_border_width(id_box1, 2, 0);
    lv_obj_set_style_border_color(id_box1, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(id_box1, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(id_box1, LV_ALIGN_CENTER, -10, -40);

    id_box2 = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(id_box2, &my_font, 0);
    lv_label_set_text(id_box2, "");
    lv_obj_set_width(id_box2, 30);
    lv_obj_set_height(id_box2, 30);
    lv_obj_set_style_border_width(id_box2, 2, 0);
    lv_obj_set_style_border_color(id_box2, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(id_box2, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(id_box2, LV_ALIGN_CENTER, 20, -40);

    // 创建指纹图像
    lv_obj_t *fingerprint_image = lv_img_create(lv_scr_act());
	lv_img_set_src(fingerprint_image, &image_fingerprint);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(fingerprint_image, 100);
    lv_obj_set_height(fingerprint_image, 100);
	lv_obj_align(fingerprint_image, LV_ALIGN_CENTER, 0, 50);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 删除指纹界面函数
void delete_fingerprint_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行指纹删除操作");
    lv_obj_set_width(title, 300);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -100);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在指定区域进行指纹删除操作");
    lv_obj_set_width(hint, 300);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

    // 创建指纹ID标签
    lv_obj_t *id_label = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(id_label, &my_font, 0);
    lv_label_set_text(id_label, "指纹ID");
    lv_obj_set_width(id_label, 100);
    lv_obj_align(id_label, LV_ALIGN_CENTER, -90, -40);
    lv_obj_set_style_text_align(id_label, LV_TEXT_ALIGN_RIGHT, 0);

    // 创建两个指纹ID输入框
	id_box3 = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(id_box3, &my_font, 0);
    lv_label_set_text(id_box3, "");
    lv_obj_set_width(id_box3, 30);
    lv_obj_set_height(id_box3, 30);
    lv_obj_set_style_border_width(id_box3, 2, 0);
    lv_obj_set_style_border_color(id_box3, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(id_box3, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(id_box3, LV_ALIGN_CENTER, -10, -40);
	
    id_box4 = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(id_box4, &my_font, 0);
    lv_label_set_text(id_box4, "");
    lv_obj_set_width(id_box4, 30);
    lv_obj_set_height(id_box4, 30);
    lv_obj_set_style_border_width(id_box4, 2, 0);
    lv_obj_set_style_border_color(id_box4, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_align(id_box4, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(id_box4, LV_ALIGN_CENTER, 20, -40);

    // 创建指纹图像
    lv_obj_t *fingerprint_image = lv_img_create(lv_scr_act());
	lv_img_set_src(fingerprint_image, &image_fingerprint);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(fingerprint_image, 100);
    lv_obj_set_height(fingerprint_image, 100);
	lv_obj_align(fingerprint_image, LV_ALIGN_CENTER, 0, 50);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 刷卡解锁界面函数
void card_unlock_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行刷卡开锁");
    lv_obj_set_width(title, 250);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在指定区域进行刷卡操作");
    lv_obj_set_width(hint, 250);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -40);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

    // 创建指纹图像
    lv_obj_t *rfid_image = lv_img_create(lv_scr_act());
	lv_img_set_src(rfid_image, &image_rfid);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(rfid_image, 100);
    lv_obj_set_height(rfid_image, 100);
	lv_obj_align(rfid_image, LV_ALIGN_CENTER, 0, 50);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 刷卡录入卡号界面函数
void enroll_card_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行刷卡录入卡号操作");
    lv_obj_set_width(title, 250);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在指定区域进行刷卡操作");
    lv_obj_set_width(hint, 250);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -40);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

    // 创建指纹图像
    lv_obj_t *rfid_image = lv_img_create(lv_scr_act());
	lv_img_set_src(rfid_image, &image_rfid);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(rfid_image, 100);
    lv_obj_set_height(rfid_image, 100);
	lv_obj_align(rfid_image, LV_ALIGN_CENTER, 0, 50);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 刷卡录入卡号界面函数
void deletel_card_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());

    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行刷卡删除卡号操作");
    lv_obj_set_width(title, 250);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请在指定区域进行刷卡操作");
    lv_obj_set_width(hint, 250);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -40);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);

    // 创建指纹图像
    lv_obj_t *rfid_image = lv_img_create(lv_scr_act());
	lv_img_set_src(rfid_image, &image_rfid);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(rfid_image, 100);
    lv_obj_set_height(rfid_image, 100);
	lv_obj_align(rfid_image, LV_ALIGN_CENTER, 0, 50);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);

    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 手机开锁界面函数
void phone_unlock_ui(void)
{
    // 清空当前屏幕
    lv_obj_clean(lv_scr_act());
    
    // 创建顶部标题标签
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(title, &my_font, 0);
    lv_label_set_text(title, "正在进行手机开锁");
    lv_obj_set_width(title, 250);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -80);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    
    // 创建提示文字标签
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_obj_set_style_text_font(hint, &my_font, 0);
    lv_label_set_text(hint, "请使用手机打开巴法云app进行开锁操作");
    lv_obj_set_width(hint, 300);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -40);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    
    // 创建指纹图像
    lv_obj_t *telphone_image = lv_img_create(lv_scr_act());
	lv_img_set_src(telphone_image, &image_telphone);      // 设置图像源
    // 设置图片大小为100x100
    lv_obj_set_width(telphone_image, 100);
    lv_obj_set_height(telphone_image, 100);
	lv_obj_align(telphone_image, LV_ALIGN_CENTER, 0, 50);
    
    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_width(back_btn, 80);
    lv_obj_set_height(back_btn, 35);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x3498db), 0);
    lv_obj_set_style_text_color(back_btn, lv_color_hex(0xffffff), 0);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -10);
    
    // 创建返回按钮标签
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_obj_set_style_text_font(back_label, &my_font, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
    lv_label_set_text(back_label, "返回");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);
    
    // 绑定返回按钮回调
    lv_obj_add_event_cb(back_btn, return_cb, LV_EVENT_CLICKED, NULL);
}

// 弹窗函数
void show_message_box(const char *message)
{
    // 定义弹窗按钮
    static const char *btns[] = {"确定", NULL};
	
    // 创建弹窗
    lv_obj_t *msgbox = lv_msgbox_create(NULL, "提示", message, btns, true);
    
	lv_obj_set_style_text_font(msgbox, &my_font, 0);
	
    // 设置弹窗样式
    lv_obj_set_width(msgbox, 200);
    
    // 对齐弹窗到屏幕中心
    lv_obj_align(msgbox, LV_ALIGN_CENTER, 0, 0);
    
    // 绑定关闭按钮回调
    lv_obj_add_event_cb(lv_msgbox_get_btns(msgbox), msgbox_close_cb, LV_EVENT_CLICKED, NULL);
}

// 按钮回调函数
static void password_unlock_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
        LV_LOG_USER("密码开锁按钮被点击");
		xSemaphoreGive(ss_keyboard_binary_sem_handle);	// 释放按键密码开锁信号量
        // 跳转到密码解锁界面
        password_unlock_ui();
    }
}

static void fingerprint_unlock_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
        LV_LOG_USER("指纹开锁按钮被点击");
		xSemaphoreGive(ss_fingerprint_unlock_sem_handle);//释放指纹开锁信号量
        // 跳转到指纹解锁界面
        fingerprint_unlock_ui();
    }
}

static void card_unlock_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
        LV_LOG_USER("刷卡开锁按钮被点击");
		xSemaphoreGive(ss_rfid_binary_sem_handle);//释放刷卡开锁信号量
        // 跳转到刷卡解锁界面
        card_unlock_ui();
    }
}

static void phone_unlock_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		xSemaphoreGive(ss_phone_unlock_binary_sem_handle);//释放手机开锁信号量
		phone_unlock_ui();
        LV_LOG_USER("手机开锁按钮被点击");
    }
}

static void change_password_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		xSemaphoreGive(ss_modify_passwd_binary_sem_handle);//释放修改密码信号量
		// 跳转到修改密码界面
		password_modify_ui();
		show_message_box("请先输入原密码");
        LV_LOG_USER("修改密码按钮被点击");
    }
}

static void enroll_fingerprint_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		xSemaphoreGive(ss_Fingerprint_Registration_binary_sem_handle);//释放录入指纹信号量
		password_unlock_ui();
		show_message_box("请先输入密码");
        LV_LOG_USER("录入指纹按钮被点击");
    }
}

static void enroll_card_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		xSemaphoreGive(ss_enroll_card_binary_sem_handle);//释放录入卡号信号量
		password_unlock_ui();
		show_message_box("请先输入密码");
        LV_LOG_USER("录入卡号按钮被点击");
    }
}

static void delete_fingerprint_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		xSemaphoreGive(ss_delete_fingerprint_binary_sem_handle);//释放删除指纹信号量
		password_unlock_ui();
		show_message_box("请先输入密码");
        LV_LOG_USER("删除指纹按钮被点击");
    }
}

static void delete_card_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		xSemaphoreGive(ss_delete_card_binary_sem_handle);//释放删除卡号信号量
		password_unlock_ui();
		show_message_box("请先输入密码");
        LV_LOG_USER("删除卡号按钮被点击");
    }
}

static void return_cb(lv_event_t *e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);
    if(event_code == LV_EVENT_CLICKED) {
		
		BaseType_t xReturned;
		
		// 删除任务
		vTaskDelete(app_task2_Handle);
		vTaskDelete(app_task3_Handle);
		vTaskDelete(app_task4_Handle);
		vTaskDelete(app_task5_Handle);
		vTaskDelete(app_task6_Handle);
		vTaskDelete(app_task7_Handle);
		vTaskDelete(app_task8_Handle);
		vTaskDelete(app_task9_Handle);
		vTaskDelete(app_task10_Handle);
		vTaskDelete(app_task11_Handle);

		// 重新创建任务
		xReturned = xTaskCreate(app_task2, "app_task2", 512,  NULL,  4,	&app_task2_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task2 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task3, "app_task3", 512,  NULL,  4,	&app_task3_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task3 create success!\r\n");
		}
		
		
		xReturned = xTaskCreate(app_task4, "app_task4", 512,  NULL,  5,	&app_task4_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task4 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task5, "app_task5", 512,  NULL,  5,	&app_task5_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task5 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task6, "app_task6", 512,  NULL,  4,	&app_task6_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task6 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task7, "app_task7", 512,  NULL,  4,	&app_task7_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task7 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task8, "app_task8", 512,  NULL,  4,	&app_task8_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task8 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task9, "app_task9", 512,  NULL,  4,	&app_task9_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task9 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task10, "app_task10", 512,  NULL,  4,&app_task10_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task10 create success!\r\n");
		}
		
		xReturned = xTaskCreate(app_task11, "app_task11", 512,  NULL,  4,&app_task11_Handle);     
		if( xReturned == pdPASS )
		{
			printf("app_task11 create success!\r\n");
		}
		
		door_lock_ui();
		
        LV_LOG_USER("返回按钮被点击");
    }
}

// 弹窗回调函数
static void msgbox_close_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    lv_msgbox_close(lv_obj_get_parent(obj));
}
