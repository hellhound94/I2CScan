/************************************************************************************************************/
/* projeto: Scanner de dispositivos I2C.																	*/
/* descrição:	Utilizando um dispositivo como o FT4232														*/
/*				ligado ao PC é possível escanear dispositivos I2C.											*/
/*																											*/		
/* autor: Abner C. Paula.																					*/
/* data: 29/05/2026.																						*/
/************************************************************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include "ftd2xx.h"
#include "libmpsse_i2c.h"

FT_STATUS i2c_read(FT_HANDLE ftHandle, UCHAR address, UCHAR reg, PUCHAR value)
{
	FT_STATUS status;
	DWORD xfer = 0;

	/********************************************************************************************************/
	/* envio o endereço do dispositivo I2C.																	*/
	status = I2C_DeviceWrite(ftHandle, address, 1, &reg, &xfer,
		I2C_TRANSFER_OPTIONS_START_BIT |
		I2C_TRANSFER_OPTIONS_BREAK_ON_NACK);

	if (status == FT_OK)
	{
		/****************************************************************************************************/
		/* agora envio o valor.																				*/
		status = I2C_DeviceRead(ftHandle, address, 1, value, &xfer,
			I2C_TRANSFER_OPTIONS_START_BIT |
			I2C_TRANSFER_OPTIONS_STOP_BIT |
			I2C_TRANSFER_OPTIONS_NACK_LAST_BYTE);
	}

	return status;
}

int main()
{
	char cChannel[10];					// buffer para leitura do numero do canal.
	DWORD channels = 0;					// numero de canais disponiveis.
	FT_STATUS status;					// variavel para armazenar o status das funcoes.
	FT_HANDLE ftHandle;					// handle do canal selecionado.
	FT_DEVICE_LIST_INFO_NODE devList;	// estrutura para armazenar as informações do canal selecionado.
	ChannelConfig channelConf;			// estrutura para configurar o canal selecionado.

	long int val = 0;					// variavel para armazenar o numero do canal convertido para inteiro.

	UCHAR address = 0x00;				// variavel para armazenar o endereço I2C a ser testado.
	UCHAR value = 0;					// variavel para armazenar o valor lido do registrador 0x00 do dispositivo I2C.
	UCHAR nAddresses = 0;				// variavel para contar o numero de dispositivos I2C localizados.

	/********************************************************************************************************/
	/* Inicializando o lib MPSSE.																			*/
	Init_libMPSSE();

	/********************************************************************************************************/
	/* Obtem o numero de canais disponiveis.																*/
	status = I2C_GetNumChannels(&channels);
	if (status != FT_OK)
	{
		printf("Erro em I2C_GetNumChannels().\n");
		goto cleanup;
	}

	if (!channels)
	{
		printf("FT4232H desconectado.\n");
		goto cleanup;
	}


	printf("Selecione o numero do canal [0 %d]: \n\n", (channels - 1));

	/********************************************************************************************************/
	/* obtenção do numero do canal e conversão para inteiro.												*/
	fgets(cChannel, sizeof(cChannel), stdin);

	char* endptr;
	errno = 0;

	val = strtol(cChannel, &endptr, 10);
	if (errno != 0)
	{
		printf("Canal Invalido.\n");
		goto cleanup;
	}

	/********************************************************************************************************/
	/* Obtendo informações do canal selecionado.															*/
	status = I2C_GetChannelInfo((int)val, &devList);
	if (status != FT_OK)
	{
		printf("Erro em I2C_GetChannelInfo().\n");
		goto cleanup;
	}

	printf("		I2C_GetNumChannels retornou %d para o canal =%d.\n", status, (int)val);

	/********************************************************************************************************/
	/*print info dev.																						*/
	printf("		Flags=0x%x.\n", devList.Flags);
	printf("		Type=0x%x.\n", devList.Type);
	printf("		ID=0x%x.\n", devList.ID);
	printf("		LocId=0x%x.\n", devList.LocId);
	printf("		SerialNumber=%s.\n", devList.SerialNumber);
	printf("		Description=%s.\n", devList.Description);
	printf("		ftHandle=%p (should be zero).\n\n", devList.ftHandle);

	/********************************************************************************************************/
	/* Abrindo o canal selecionado.																			*/
	status = I2C_OpenChannel((int)val, &ftHandle);
	if (status != FT_OK)
	{
		printf("Erro em I2C_OpenChannel().\n");
		goto cleanup;
	}

	/********************************************************************************************************/
	/* Iniciando canal selecionado.																			*/
	channelConf.ClockRate = I2C_CLOCK_STANDARD_MODE;
	channelConf.LatencyTimer = 10;
	channelConf.Options = 0;
	
	status = I2C_InitChannel(ftHandle, &channelConf);
	if (status != FT_OK)
	{
		printf("Erro em I2C_InitChannel().\n");
		goto close_channel;
	}

	printf("\naguarde...\n\n");

	/********************************************************************************************************/
	/* tentando ler o valor do registrador 0x00 de cada endereço I2C possível.								*/
	while(address <= 127)	{
		status = i2c_read( ftHandle, address, 0x00, &value);
		if (status == FT_OK)
		{
			printf("I2C Address: 0x%x.\n", address);

			nAddresses++;
		}
		address++;
	}

	if (!nAddresses)
	{
		printf("\n\nNenhum dispositivo I2C localizado, verifique a conexao ou tente outro canal.\n\n");

		goto close_channel;
	}
	else
	{
		printf("\n\n%d dispositivos localizados.\n\n", nAddresses);
	}

	/********************************************************************************************************/
	/* Fechando o canal.																					*/
	close_channel:
		status = I2C_CloseChannel(ftHandle);

	/********************************************************************************************************/
	/* Limpando a bagunça.																					*/
	cleanup:
		Cleanup_libMPSSE();


	system("pause");

	return 0;
}

