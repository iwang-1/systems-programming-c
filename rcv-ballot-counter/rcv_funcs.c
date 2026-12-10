#include "rcv.h"

int LOG_LEVEL = 0;

void vote_print(vote_t *vote){
    
    printf("#%04i:",vote->id);

    for(int i=0;i<MAX_CANDIDATES;i++){
        int toprint=vote->candidate_order[i];
        
        if(toprint==NO_CANDIDATE){
            break;
        }
        else if(i==vote->pos){
            printf("<%d>",toprint);
        }
        else{
            printf(" %d ",toprint);
        }
    }

}

int vote_next_candidate(vote_t *vote, char *candidate_status){
    int cur=vote->candidate_order[(vote->pos)];

    if(cur==NO_CANDIDATE){
        return NO_CANDIDATE;
    }
    
    cur=vote->candidate_order[++(vote->pos)];

    while(cur!=NO_CANDIDATE){
        if(candidate_status[cur]==CAND_ACTIVE){
            
            return cur;
        }
        cur=vote->candidate_order[++(vote->pos)];
    }
    return NO_CANDIDATE;
}

void tally_print_table(tally_t *tally){
    printf("NUM COUNT %%PERC S NAME\n");

    double total=0;

    for(int i=0;i<tally->candidate_count;i++){
        total+=tally->candidate_vote_counts[i];
    }

    for(int i=0;i<tally->candidate_count;i++){
        printf("%3i ",i);

        if(tally->candidate_status[i]==CAND_DROPPED){
            printf("%5s     - ","-");
        }
        else{
            if(total==0){
                total=1;
            }
            printf("%5i %5.1f ",tally->candidate_vote_counts[i],tally->candidate_vote_counts[i]*100/total);
        }

        if(tally->candidate_status[i]==CAND_ACTIVE){
            printf("A ");
        }
        else if(tally->candidate_status[i]==CAND_MINVOTES){
            printf("M ");
        }
        else if(tally->candidate_status[i]==CAND_DROPPED){
            printf("D ");
        }
        printf("%s\n",tally->candidate_names[i]);
        
    }

    if(tally->invalid_vote_count>0){
            printf("Invalid vote count: %d\n",tally->invalid_vote_count);
    }
}

void tally_set_minvote_candidates(tally_t *tally){

    int toPrint=0;
    if(LOG_LEVEL>=LOG_MINVOTE){
        toPrint=1;
    }

    int min=2147483647;

    for(int i=0;i<tally->candidate_count;i++){
        if(tally->candidate_status[i]!=CAND_DROPPED&&min>=tally->candidate_vote_counts[i]){
            min=tally->candidate_vote_counts[i];
        }
    }
    if(toPrint){
        if(min==2147483647){
            printf("LOG: No MIN VOTE count found\n");
        }
        else{
        printf("LOG: MIN VOTE count is %i\n",min);
        }
        
    }
    
    for(int i=0;i<tally->candidate_count;i++){
        if(tally->candidate_status[i]!=CAND_DROPPED&&tally->candidate_vote_counts[i]==min){
            if(toPrint){
                printf("LOG: MIN VOTE COUNT for candidate %i: %s\n",i,tally->candidate_names[i]);
            }
             tally->candidate_status[i]=CAND_MINVOTES;
        }
    }
    

}

int tally_condition(tally_t *tally){

    int tallyCount[2]={0,0};

    for(int i=0;i<tally->candidate_count;i++){
        if(tally->candidate_status[i]==CAND_ACTIVE){
            tallyCount[0]++;
        }
        else if(tally->candidate_status[i]==CAND_MINVOTES){
            tallyCount[1]++;
        }
        else if(tally->candidate_status[i]!=CAND_DROPPED){
            return TALLY_ERROR;
        }
    
    }
    if(tallyCount[0]==1){
        return TALLY_WINNER;
    }
    if(tallyCount[0]>1){
        return TALLY_CONTINUE;
    }
    if(tallyCount[1]>=2){
        return TALLY_TIE;
    }
    return TALLY_ERROR;
    
    
}

vote_t *vote_make_empty(){
    vote_t *temp=malloc(sizeof(vote_t));
    temp->id=-1;
    temp->pos=-1;
    for(int i=0;i<MAX_CANDIDATES;i++){
        temp->candidate_order[i]=NO_CANDIDATE;
    }
    temp->next=NULL;
    return temp;
}

void tally_free(tally_t *tally){
    
    for(int i=0;i<MAX_CANDIDATES;i++){
        if(tally->candidate_votes[i]!=NULL){
            vote_t *temp=tally->candidate_votes[i];
            vote_t *next;

            while(temp!=NULL){
                
                next=temp->next;
                free(temp);
                temp=next;
            }
        }
        
    }

    vote_t *temp=tally->invalid_votes;
            vote_t *next;
            while(temp!=NULL){
                
                next=temp->next;
                free(temp);
                temp=next;
            }
    free(tally);
}

void tally_add_vote(tally_t *tally, vote_t *vote){

    int spot=vote->candidate_order[vote->pos];

    if(spot==NO_CANDIDATE){
        tally->invalid_vote_count++;
        vote->next=tally->invalid_votes;
        tally->invalid_votes=vote;
    }
    else{
        tally->candidate_vote_counts[spot]++;
        vote->next=tally->candidate_votes[spot];
        tally->candidate_votes[spot]=vote;
    }
}

void tally_print_votes(tally_t *tally){
    vote_t *cur;
    int count;

    for(int i=0;i<tally->candidate_count;i++){
        printf("VOTES FOR CANDIDATE %d: %s\n",i,tally->candidate_names[i]);
        cur=tally->candidate_votes[i];
        count=0;
        while(cur!=NULL){
            count++;
            printf("  ");
            vote_print(cur);
            printf("\n");
            cur=cur->next;
        }
        printf("%d  votes total\n",count);
    }
    if(tally->invalid_vote_count>0){
        printf("INVALID VOTES\n");
        cur=tally->invalid_votes;
        count=0;

        while(cur!=NULL){
            count++;
            printf("  ");
            vote_print(cur);
            printf("\n");
            cur=cur->next;
        }
        printf("%d  votes total\n",count);
    }

}

void tally_transfer_first_vote(tally_t *tally, int candidate_index){
    
    if(tally->candidate_vote_counts[candidate_index]==0){
        return;
    }

    vote_t *cur=tally->candidate_votes[candidate_index]->next;
    int newPos=vote_next_candidate(tally->candidate_votes[candidate_index],tally->candidate_status);
    
    if(LOG_LEVEL >= LOG_VOTE_TRANSFERS){
        printf("LOG: Transferred Vote ");
        vote_print(tally->candidate_votes[candidate_index]);
        if(newPos==NO_CANDIDATE){
            printf(" from %d %s to Invalid Votes\n",candidate_index,tally->candidate_names[candidate_index]);
        }
        else{
            printf(" from %d %s to %d %s\n",candidate_index,tally->candidate_names[candidate_index],newPos,tally->candidate_names[newPos]);
        }
        
    }
    
    tally_add_vote(tally, tally->candidate_votes[candidate_index]);

    (tally->candidate_vote_counts[candidate_index])--;

    tally->candidate_votes[candidate_index]=cur;
    

    
}

void tally_drop_minvote_candidates(tally_t *tally){

    for(int i=0;i<tally->candidate_count;i++){

        if(tally->candidate_status[i]==CAND_MINVOTES){
            
            while(tally->candidate_votes[i]!=NULL){
                tally_transfer_first_vote(tally,i);
            }
            if(LOG_LEVEL >= LOG_DROP_MINVOTES){
                printf("LOG: Dropped Candidate %i: %s\n",i,tally->candidate_names[i]);
            }
            tally->candidate_status[i]=CAND_DROPPED;
        }
    }
    return;
}

void tally_election(tally_t *tally){
    int count=1;
    int curCon=TALLY_CONTINUE;

    while(curCon==TALLY_CONTINUE){
        printf("=== ROUND %01i ===\n",count);

        tally_drop_minvote_candidates(tally);

        tally_print_table(tally);
        if(LOG_LEVEL >= LOG_SHOWVOTES){
            tally_print_votes(tally);
           
        }

        tally_set_minvote_candidates(tally);
        
        count++;
        curCon=tally_condition(tally);
    }

    if(curCon==TALLY_WINNER){
        int cur;

        for(cur=0;cur<tally->candidate_count;cur++){
            if(tally->candidate_status[cur]==CAND_ACTIVE){
                break;
            }
        }
        printf("Winner: %s (candidate %01i)\n",tally->candidate_names[cur],cur);
    }
    
    if(curCon==TALLY_TIE){
        int temp[tally->candidate_count];
        int count=0;

        for(int i=0;i<tally->candidate_count;i++){
            if(tally->candidate_status[i]==CAND_MINVOTES){
                temp[count]=i;
                count++;
            }
        }

        printf("Multiway Tie Between:\n");
        for(int i=0;i<count;i++){
            
            printf("%s (candidate %i)\n",tally->candidate_names[temp[i]],temp[i]);
        }
    }
    if(curCon==TALLY_ERROR){
        printf("Something is rotten in the state of Denmark\n");
    }
}

tally_t *tally_from_file(char *fname){

    int toPrint=0;
    if(LOG_LEVEL >= LOG_FILEIO){
        toPrint=1;
    }

    FILE *file=fopen(fname,"r");

    if(file==NULL){
        printf("ERROR: couldn't open file '%s'\n",fname);
        return NULL;
    }

    tally_t *toReturn=malloc(sizeof(tally_t));
    
    fscanf(file,"%i",&toReturn->candidate_count);
    toReturn->invalid_vote_count=0;
    toReturn->invalid_votes=NULL;

    for(int i=0;i<MAX_CANDIDATES;i++){
        toReturn->candidate_status[i]=CAND_ACTIVE;
        toReturn->candidate_vote_counts[i]=0;
        toReturn->candidate_votes[i]=NULL;
    }

    if(toPrint){
        printf("LOG: File '%s' opened\n",fname);
        printf("LOG: File '%s' has %i candidtes\n",fname,toReturn->candidate_count);
    }

    for(int i=0;i<toReturn->candidate_count;i++){
        fscanf(file,"%s",toReturn->candidate_names[i]);
        
        if(toPrint){
            printf("LOG: File '%s' candidate %i is %s\n",fname,i,toReturn->candidate_names[i]);
        }
    }
    
    int ret=0;
    int cur=1;

    while(ret != EOF){
        
        vote_t *temp=malloc(sizeof(vote_t));
        temp->id=cur++;
        temp->pos=0;
        int rei;

        rei=fscanf(file,"%i",&temp->candidate_order[0]);
        if(rei==EOF){
            free(temp);
            break;
        }

        for(int i=1;i<toReturn->candidate_count;i++){
            rei=fscanf(file,"%i",&temp->candidate_order[i]);
        }

        temp->candidate_order[toReturn->candidate_count]=NO_CANDIDATE;
        if(toPrint){
            printf("LOG: File '%s' vote ",fname);
            vote_print(temp);
            printf("\n");
        }
        tally_add_vote(toReturn,temp);
    }
    if(toPrint){
        printf("LOG: File '%s' end of file reached\n",fname);
    }
    fclose(file);
    return toReturn;
}

int main(int argc, char *argv[]);
