/*
 * fat.c
 *
 *  Created on: Aug 29, 2018
 *      Author: Lukasz
 */


#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "utils/cmdline.h"
#include "utils/uartstdio.h"
#include "utils/ustdlib.h"
#include "fatfs/src/ff.h"
#include "fatfs/src/diskio.h"
#include "drivers/pinout.h"

#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "drivers/pinout.h"
#include "driverlib/watchdog.h"

#include "fatfs/src/ff.h"
#include "fatfs/src/diskio.h"

#include "kama_types.h"

extern system_status_t system_status;
volatile unsigned buf_ind=0;//896 works fine

void SendBuffToClient(short);
//*****************************************************************************
//
// The following are data structures used by FatFs.
//
//*****************************************************************************
FATFS g_sFatFs;
DIR g_sDirObject;
FILINFO g_sFileInfo;
FIL g_sFileObject;
char g_FileName[25];
char LogFileName[] = {"LogFileKamaSM04"};
unsigned int bw;
#define PATH_BUF_SIZE   80

//*****************************************************************************
//
// This buffer holds the full path to the current working directory.  Initially
// it is root ("/").
//
//*****************************************************************************
//EXTERN char g_pcCwdBuf[PATH_BUF_SIZE] = "/";

//*****************************************************************************
//
// A temporary data buffer used when manipulating file paths, or reading data
// from the SD card.
//
//*****************************************************************************
char g_pcTmpBuf[PATH_BUF_SIZE];

char g_pcCwdBuf[PATH_BUF_SIZE] = "/";

unsigned int SDRAM_data_chunk=15840;//63360
char header[2];//Header of the file saved in the FAT file format.
//unsigned char SdTempBuf[15840];//[63360]
bool DateTimeDisplayGet(char *, uint32_t);
void power_off(void);


unsigned int SD_CARD_ENABLE_BASE=GPIO_PORTH_BASE;
unsigned int SD_CARD_ENABLE_PIN=GPIO_PIN_0;
/*------------------------------------------------------------/
/ Open or create a file in append mode
/ (This function was sperseded by FA_OPEN_APPEND flag at FatFs R0.12a)
/------------------------------------------------------------*/

// reverses a string 'str' of length 'len'
void reverse(char *str, int len)
{
    int i=0, j=len-1, temp;
    while (i<j)
    {
        temp = str[i];
        str[i] = str[j];
        str[j] = temp;
        i++; j--;
    }
}

// Converts a given integer x to string str[].  d is the number
// of digits required in output. If d is more than the number
// of digits in x, then 0s are added at the beginning.
// Converts a given integer x to string str[].  d is the number
// of digits required in output. If d is more than the number
// of digits in x, then 0s are added at the beginning.
int intToStr(int x, char str[], int d)
{
  int i = 0;
  if(x==0)
  {
      str[i++]='0';
  }
  else
  {
      while (x)
      {
          str[i++] = (x%10) + '0';
          x = x/10;
      }
  }


  // If number of digits required is more, then
  // add 0s at the beginning
  while (i < d)
      str[i++] = '0';

  reverse(str, i);
//  str[i] = '\0';
  return i;
}

//FRESULT open_append (
//    FIL* fp,            /* [OUT] File object to create */
//    const char* path    /* [IN]  File name to be opened */
//)
//{
//    FRESULT fr;
//
//    /* Opens an existing file. If not exist, creates a new file. */
//    fr = f_open(fp, path, FA_WRITE | FA_OPEN_ALWAYS);
//    if (fr == FR_OK) {
//        /* Seek to end of the file to append data */
//        fr = f_lseek(fp, f_size(fp));
//        if (fr != FR_OK)
//            f_close(fp);
//    }
//    return fr;
//}
//*****************************************************************************
//
// This function implements the "wr" command
//
//*****************************************************************************
int
//Cmd_wr(int argc, char *argv, unsigned short *rdata2, unsigned int num_of_bytes)
Cmd_wr(int argc, char *argv, unsigned char *rdata2, unsigned int num_of_bytes)
{
    FRESULT iFResult;
    //
    // First, check to make sure that the current path (CWD), plus the file
    // name, plus a separator and trailing null, will all fit in the temporary
    // buffer that will be used to hold the file name.  The file name must be
    // fully specified, with path, to FatFs.
    //
    if(strlen(g_pcCwdBuf) + strlen(argv) + 1 + 1 > sizeof(g_pcTmpBuf))
    {
        UARTprintf("Resulting path name is too long\n");
        return(0);
    }
    //
    // Copy the current path to the temporary buffer so it can be manipulated.
    //
    strcpy(g_pcTmpBuf, g_pcCwdBuf);

    //
    // If not already at the root level, then append a separator.
    //
    if(strcmp("/", g_pcCwdBuf))
    {
        strcat(g_pcTmpBuf, "/");
    }

    //
    // Now finally, append the file name to result in a fully specified file.
    //
    strcat(g_pcTmpBuf, argv);

//    iFResult  = f_write(&g_sFileObject, &SD_buff_str[0], (j*30), &bw);    /* Write data to the file */
    iFResult  = f_write(&g_sFileObject, (void *)rdata2, num_of_bytes, &bw);    /* Write data to the file */

    if(iFResult != FR_OK)
    {
        UARTprintf(" SD card error \n>");
        return((int)iFResult);
    }
    iFResult = f_sync(&g_sFileObject);
    if(iFResult != FR_OK)
    {
        UARTprintf(" SD card error \n>");
        return((int)iFResult);
    }
    //
    return(0);
}

//*****************************************************************************
//
// This function implements the initialization of file in FAT file system
//
//*****************************************************************************
int
Cmd_wr_header(int argc, char *argv)
{
    //
    // First, check to make sure that the current path (CWD), plus the file
    // name, plus a separator and trailing null, will all fit in the temporary
    // buffer that will be used to hold the file name.  The file name must be
    // fully specified, with path, to FatFs.
    //
    if(strlen(g_pcCwdBuf) + strlen(argv) + 1 + 1 > sizeof(g_pcTmpBuf))
    {
        UARTprintf("Resulting path name is too long\n");
        return(0);
    }

    //
    // Copy the current path to the temporary buffer so it can be manipulated.
    //
    strcpy(g_pcTmpBuf, g_pcCwdBuf);

    //
    // If not already at the root level, then append a separator.
    //
    if(strcmp("/", g_pcCwdBuf))
    {
        strcat(g_pcTmpBuf, "/");
    }
    //
    // Now append the file name to result in a fully specified file.
    //
    strcat(g_pcTmpBuf, argv);


    FRESULT iFResult;
    if(argc == 0)
    {
        strcpy(header,"@");
        /* open/create a text file */
        iFResult = f_open(&g_sFileObject,  g_pcTmpBuf, FA_WRITE | FA_OPEN_ALWAYS);
        if(iFResult != FR_OK)
        {
            UARTprintf(" SD card error \n>");
            return((int)iFResult);
        }
    }
    else
    {
        strcpy(header,"@");
        iFResult  = f_lseek(&g_sFileObject, f_size(&g_sFileObject));
    }
//    iFResult  = f_write(&g_sFileObject, &header[0], 1, &bw);    /* Write data to the file */
//    if(iFResult != FR_OK)
//    {
//        UARTprintf(" SD card error \n>");
//        return((int)iFResult);
//    }
    iFResult = f_sync(&g_sFileObject);
    if(iFResult != FR_OK)
    {
        UARTprintf(" SD card error \n>");
        return((int)iFResult);
    }

    return(0);
}


//void GpioInit(void)//Just for testing
//{
////GPIOPinTypeGPIOOutput(GPIO_PORTJ_BASE, GPIO_PIN_1|GPIO_PIN_0);
//    GPIOPinTypeGPIOOutput(DEBUG_base, DEBUG_pin1);
//    GPIOPinTypeGPIOOutput(DEBUG_base, DEBUG_pin2);
//}
//
//*****************************************************************************
//
// This is the handler for sending. If flag is MEAS_READ_FLAG than send directly
// from SDRAM, omit saving to SD card. If flag is MEAS_FLAG than save file to SD
// card without sending to the client.
//
//*****************************************************************************
void send_data(unsigned char flag)
{
//    if(flag == MEAS_FLAG || flag == AUTOMATIC_MEAS_FLAG)
//    {
//        FRESULT iFResult;
//        iFResult  = f_write(&g_sFileObject, "CH:", 3, &bw);    /* Write data to the file */
//        iFResult  = f_write(&g_sFileObject, (void*)Channels, 4, &bw);    /* Write data to the file */
//        iFResult  = f_write(&g_sFileObject, "FREQ:", 5, &bw);    /* Write data to the file */
//        iFResult  = f_write(&g_sFileObject, (void*)&FrequencyIndex, 1, &bw);    /* Write data to the file */
//
//        //
//        // Save on the SD card one array of rdata2
//        //
//        static int res, count;
//        int num_of_writes;
//    //    int num_of_writes2;
//        send_sign=0;
//    //    num_of_writes2=(g_pui16EPISdram-g_pui16EPISdram2);
//        num_of_writes=(int)((g_pui16EPISdram-g_pui16EPISdram2)/SDRAM_data_chunk*2);
//
//        for(count=0;count<num_of_writes;count++)
//        {
//    //        memcpy((void*)SdTempBuf,(void*)(g_pui16EPISdram2+SDRAM_data_chunk*count/2),SDRAM_data_chunk);
//            res=Cmd_wr(0,g_FileName,(unsigned char*)(g_pui16EPISdram2+SDRAM_data_chunk*count/2),SDRAM_data_chunk);
//    //        res=Cmd_wr(0,g_FileName,SdTempBuf,SDRAM_data_chunk);
//            if(res != FR_OK)
//            {
//                UARTprintf(" SD card error \n>");
//            }
//            #ifdef WATCHDOG
//            WatchdogReloadSet(WATCHDOG0_BASE, g_SysClock*WatchdogTimeoutSeconds);//Reload watchdog timer
//            #endif
//        }
//    //    memcpy((void*)SdTempBuf,(void*)(g_pui16EPISdram2+SDRAM_data_chunk*count/2),((g_pui16EPISdram-g_pui16EPISdram2)*2-SDRAM_data_chunk*count));
//        res=Cmd_wr(0,g_FileName,(unsigned char*)(g_pui16EPISdram2+SDRAM_data_chunk*count/2),((g_pui16EPISdram-g_pui16EPISdram2)*2-SDRAM_data_chunk*count));//Write leftover to SD card
//    //    res=Cmd_wr(0,g_FileName,SdTempBuf,((g_pui16EPISdram-g_pui16EPISdram2)*2-SDRAM_data_chunk*count));
//        if(res != FR_OK)
//        {
//            UARTprintf(" SD card error \n>");
//        }
//        static int res2;
//        res2+=1;
//    }
}


void SdTurnOn(void)
{
    GPIOPinWrite(SD_CARD_ENABLE_BASE, SD_CARD_ENABLE_PIN, SD_CARD_ENABLE_PIN);//
}

void SdTurnOff(void)
{
    GPIOPinWrite(SD_CARD_ENABLE_BASE, SD_CARD_ENABLE_PIN, 0);//
}

void SdMount(void)
{
    FRESULT iFResult;
    iFResult = f_mount(0, &g_sFatFs);
    if(iFResult==FR_OK)
    {
        system_status.sd_card_mounted=1;
    }
    else
    {
        system_status.sd_card_mounted=0;
    }
}

void SdUnmount(void)
{
    FRESULT iFResult;
    iFResult = f_mount(0, NULL);//Unmount
//    if(iFResult==FR_OK)
//    {
    system_status.sd_card_mounted=0;
//    }
}

/*
 *
 * Create a log file with month and year appended at the end. Each month new file will be started.
 *
 */
void SdOpenLogFile(void)
{
    char date_time_str[25];
    DateTimeDisplayGet(date_time_str, (uint32_t)sizeof(date_time_str));//Copy a string with current date and time
    if(*date_time_str != NULL)
    {
        char temp[9];
        strncpy(temp,(date_time_str+2), 8);// Extract _MM_YYYY
        temp[8] = NULL;
        strcat(LogFileName, temp);
        strcat(LogFileName, ".txt");
        strcpy(g_FileName, LogFileName);
        Cmd_wr_header(0, g_FileName);
    }
    else
    {
        strcat(LogFileName, ".txt");
        strcpy(g_FileName, LogFileName);
        Cmd_wr_header(0, g_FileName);
    }

}

void SdCheck(void)
{
//    memset(CustomFileName,48,sizeof(CustomFileName));//Erase the custom file name, set to "000..0"
//    CustomFileName[16]=0;//End with a NULL character

    FRESULT iFResult;
    SdMount();
    iFResult = f_open(&g_sFileObject,  "DiscTest.txt", FA_WRITE);
    if(iFResult != FR_NO_FILE)
    {
        UARTprintf(" SD card not recognized \n>");
        SdUnmount();
        return;
    }
    else
    {
        UARTprintf(" SD card mounted \n>");
    }

//    iFResult = f_close(&g_sFileObject);
//    bool NameRes;
//    NameRes=DateTimeDisplayGet(g_FileName,
//                                     sizeof(g_FileName));   /* This call verifies if the time and date were set by the user. */
}

void SdClose(void)
{
    //
    // SD card SPI bus.
    //
//    Cmd_wr_header(1,g_FileName);
    FRESULT iFResult;
    iFResult = f_close(&g_sFileObject);
    if(iFResult == FR_OK)
        UARTprintf(" File saved on SD card \n>");
    else
        UARTprintf(" File failed to save on SD card \n>");
    SdUnmount();
    power_off();//Power off the SPI bus
}

//short CopyExistingNames2Buff(unsigned char *BufZero)
////{
////    FRESULT res;
////    FILINFO fno;
////    int i,len=0,j=0;
////    char *fn;   /* This function is assuming non-Unicode cfg. */
////    #if _USE_LFN
////        static char lfn[_MAX_LFN + 1];
////        fno.lfname = lfn;
////        fno.lfsize = sizeof lfn;
////    #endif
////
////    char root[]="/";
////    res = f_opendir(&g_sDirObject, root);                       /* Open the directory */
////    if (res == FR_OK) {
////        i = strlen("/");
////        for (;;) {
////            res = f_readdir(&g_sDirObject, &fno);                   /* Read a directory item */
////            if (res != FR_OK || fno.fname[0] == 0) break;  /* Break on error or end of dir */
////            if (fno.fname[0] == '.') continue;             /* Ignore dot entry */
////            #if _USE_LFN
////                        fn = *fno.lfname ? fno.lfname : fno.fname;
////            #else
////                        fn = fno.fname;
////            #endif
////            if (fno.fattrib & AM_DIR)
////            {
////                /* It is a directory */
////            }
////            else
////            {
////                if(len>=BUF_SIZE)//Make sure all file names will fit into the TCP buffer
////                {
////                    UARTprintf(" Too long \n>");
////                    return;
////                }
////                strcpy((char *)Buf,(const char*)fn);
////                *(Buf+strlen(fn))='\n';
////                Buf=Buf+strlen(fn)+1;
////                j+=1;//Count files
////                len+=strlen(fn);//Keep track of total size
////            }
////        }
////        if(j==0)
////        {
////            strcpy((char *)Buf,"No files stored\n");
////            Buf=Buf+strlen("No files stored\n");
////        }
////        *Buf=0;
////    }
////}
//
//{
//    unsigned char *Buf;
//    char FilesCount[5];//Store number of files in string
//    Buf=BufZero;
//    FRESULT res;
//    FILINFO fno;
//    short len=0,j=0;
//    char *fn;   /* This function is assuming non-Unicode cfg. */
//    #if _USE_LFN
//        static char lfn[_MAX_LFN + 1];
//        fno.lfname = lfn;
//        fno.lfsize = sizeof lfn;
//    #endif
//
//    char root[]="/";
//    res = f_opendir(&g_sDirObject, root);                       /* Open the directory */
//    if (res == FR_OK) {
////        i = strlen("/");
//        for (;;) {
//            res = f_readdir(&g_sDirObject, &fno);                   /* Read a directory item */
//            if (res != FR_OK || fno.fname[0] == 0) break;  /* Break on error or end of dir */
//            if (fno.fname[0] == '.') continue;             /* Ignore dot entry */
//            #if _USE_LFN
//                        fn = *fno.lfname ? fno.lfname : fno.fname;
//            #else
//                        fn = fno.fname;
//            #endif
//            if (fno.fattrib & AM_DIR)
//            {
//                /* It is a directory */
//            }
//            else
//            {
//                if(len>=(BUF_SIZE-g_FileNameLen-strlen("# of files:")-5))//Make sure all file names and files count will fit into the TCP buffer
//                {
//                    *(Buf-1)=0;//Get rid of /n character in last element of chunk, for display purposes on PC side
//                    SendBuffToClient(len);
//                    Buf=BufZero;
//                    len=0;
//                }
//                strcpy((char *)Buf,(const char*)fn);
//                *(Buf+strlen(fn))='\n';
//                Buf=Buf+strlen(fn)+1;
//                j+=1;//Count files
//                len+=strlen(fn)+1;//Keep track of total size
//            }
//        }
//        if(j==0)
//        {
//            strcpy((char *)Buf,"No files stored\n");
//            Buf=Buf+strlen("No files stored\n");
//            return strlen("No files stored\n");
//        }
//    }
//    /* Add files count at the end of file list */
//    strcpy((char *)Buf,"# of files:");
//    Buf=Buf+strlen("# of files:");
//    intToStr((int)j,FilesCount,4);
//    FilesCount[4]=0;//NULL termination
//    strcpy((char *)Buf,(char *)FilesCount);
//    Buf=Buf+5;
//    *Buf=0x0a;//New line character
//    len+=strlen("# of files:")+5;
//    /* End */
//    return len;
//}

//unsigned short DeleteExistingFile(unsigned char *Name, int BufSize)
//{
//    FRESULT res=FR_NO_FILE;
//    unsigned short BegInd=0, EndInd=0, Ind, DeletedCount=0;
//    char *FileName,*p;
//    char root[]="/";
//    p=strstr((const char*)Name,"PACKET:");
//    BegInd=(short)(p-Name+8);//account for "PACKET:X". Make sure right starting point for file names is used
//    for(Ind=0; Ind<=BufSize; Ind++)
//    {
//        if(Name[Ind]==32 || Name[Ind]==0 || Name[Ind]==10)//32 is a ' ' character, 0 is a NULL termination mark, '10' is a new line character
//        {
//            EndInd=Ind;
//            FileName = (char *)malloc(EndInd-BegInd+strlen(root));//Plus '/' root directory
//            strcpy(FileName,root);
//            *(Name+EndInd)=0;//NULL termination
//            strcpy(FileName+strlen(root),(const char*)(Name+BegInd));
//            res=f_unlink (FileName);
//            if(res==FR_OK)
//                DeletedCount+=1;
//            BegInd=Ind+1;
//            free(FileName);
////            UARTprintf("%s",FileName);//Print to serial name of the deleted file
//        }
//
//        /* Clear the timer interrupt. If many long files are deleted we could time-out */
//        #ifdef WATCHDOG
//        WatchdogReloadSet(WATCHDOG0_BASE, g_SysClock*WatchdogTimeoutSeconds);//Reload watchdog timer
//        #endif
//        /* End */
//    }
//    return DeletedCount;
//}

///*!
//    \brief This function checks the filename specified in the TFTP header. First two bytes designate the opcode.
//
//    \param      Pointer to the TFTP header containing opcode, file name, transfer type.
//
//    \return     signed long, returns 0 if desired file doesn't exist.
//*/
//unsigned char ValidateFile(unsigned char *Name)
//{
//    char root[]="/";
//    char *FileName;
//    FILINFO fno;
////    #if _USE_LFN
////        static char lfn[_MAX_LFN + 1];
////        fno.lfname = lfn;
////        fno.lfsize = sizeof lfn;
////    #endif
//    FileName=malloc(strlen((char*)(Name))+strlen(root)+1);//Plus root character and NULL termination
//    strcpy(FileName,root);
//    strcpy((FileName+strlen(root)),(char *)(Name));
//    FileName[strlen(FileName)]=0;//strcpy() doesn't copy NULL, f_stat requires NULL terminated string
//    if(f_stat((const TCHAR*)(FileName),&fno)!=FR_OK)
//    {
//        free(FileName);
//        return 0;
//    }
//    free(FileName);
//    return 1;
//}
///*!
//    \brief This function checks the filename specified in the TFTP header. First two bytes designate the opcode.
//
//    \param      Pointer to the TFTP header containing opcode, file name, transfer type.
//
//    \return     signed long, returns 0 if desired file doesn't exist.
//*/
//unsigned int FatGetFileSize(char *FileName)
//{
////    #if _USE_LFN
////        static char lfn[_MAX_LFN + 1];
////        fno.lfname = lfn;
////        fno.lfsize = sizeof lfn;
////    #endif
//    if(f_open(&g_sFileObject,FileName, FA_READ)!=FR_OK)
//    {
//        return 0;
//    }
//    else
//    {
//        f_lseek(&g_sFileObject,0);//Put the read/write pointer to the beginning of a file
//        unsigned int size;
//        size=f_size(&g_sFileObject);
//        return (size==0) ? 1 : size;//Allow to download files of zero size
//    }
//}
///*!
//    \brief This function checks the filename specified in the TFTP header. First two bytes designate the opcode.
//
//    \param      Pointer to the TFTP header containing opcode, file name, transfer type.
//
//    \return     signed long, returns 0 if desired file doesn't exist.
//*/
//int FatGetData(unsigned char *Buf, unsigned int ReadSize)
//{
//    unsigned int NumOfReadBytes;
//    if(f_read(&g_sFileObject,(void *)Buf,ReadSize,&NumOfReadBytes)!=FR_OK)
//    {
//        return -1;
//    }
//    else
//    {
//        return NumOfReadBytes;
//    }
//}
