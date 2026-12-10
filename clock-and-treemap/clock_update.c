#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "clock.h"

int set_tod_from_ports(tod_t *tod){
    
    if(CLOCK_TIME_PORT<0||CLOCK_TIME_PORT>16*86400){
        return 1;
    }
    
    int temp = CLOCK_TIME_PORT & 0b1111;
    int carry=0;

    if(temp>=8){
        carry=1;
    }
    
    temp=CLOCK_TIME_PORT>>4;

    if(carry){
        temp++;
    }

    tod->day_secs=temp;
    tod->ampm=1;

    tod->time_hours=temp/3600;
    temp=temp%3600;

    if(tod->time_hours>=12){
        tod->time_hours%=12;
        tod->ampm=2;
    }

    if(tod->time_hours==0){
        tod->time_hours=12;
    }

    tod->time_mins=temp/60;
    temp=temp%60;

    tod->time_secs=temp;
    return 0;
}

int set_display_from_tod(tod_t tod, int *display){
    if((tod.ampm!=1&&tod.ampm!=2)||tod.time_hours<0||tod.time_hours>12||tod.time_mins<0||tod.time_mins>59||tod.time_secs<0||tod.time_secs>59){
        return 1;
    }

    *display=0;

    int nums[10];
    nums[0]=0b1110111;
    nums[1]=0b0100100;
    nums[2]=0b1011101;
    nums[3]=0b1101101;
    nums[4]=0b0101110;
    nums[5]=0b1101011;
    nums[6]=0b1111011;
    nums[7]=0b0100101;
    nums[8]=0b1111111;
    nums[9]=0b1101111;

    if(tod.ampm==2){
        *display=*display|(1 << 29);
    }
    else{
        *display=*display|(1 << 28);
    }

    if(tod.time_hours>=10){
        *display=*display|(nums[1] << 21);
    }
    
    *display=*display|(nums[tod.time_hours%10] << 14);
    *display=*display|(nums[tod.time_mins/10] << 7);
    *display=*display|(nums[tod.time_mins%10] << 0);
    return 0;
}

int clock_update(){
    tod_t tod;

    int error=set_tod_from_ports(&tod);
    if(error){
        return 1;
    }

    error=set_display_from_tod(tod,&CLOCK_DISPLAY_PORT);
    if(error){
        return 1;
    }
    return 0;
}
