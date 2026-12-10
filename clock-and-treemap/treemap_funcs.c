#include "treemap.h"
void treemap_init(treemap_t *tree){
    tree->root=NULL;

}

int treemap_add(treemap_t *tree, char key[], char val[]){
    tmnode_t *cur=tree->root;
    
    tmnode_t *temp=malloc(sizeof(tmnode_t));
    temp->left=NULL;
    temp->right=NULL;
    strcpy(temp->key,key);
    strcpy(temp->val,val);

    if(cur==NULL){
        tree->root=temp;
        return 1;
    }

    while(1){

        if(strcmp(cur->key,key)==0){
            strcpy(cur->val,val);

            free(temp);
            return 0;
        }

        if(strcmp(cur->key,key)>0){

            if(cur->left==NULL){
                cur->left=temp;
                return 1;
            }
            cur=cur->left;
        }
        else{

            if(cur->right==NULL){
                cur->right=temp;
                return 1;
            }
            cur=cur->right;
        }

    }
    return -1;
}

char *treemap_get(treemap_t *tree, char key[]){
    tmnode_t *temp=tree->root;

    while(temp!=NULL){

        if(strcmp(temp->key,key)==0){
            return temp->val;
        }

        if(strcmp(temp->key,key)>0){
            temp=temp->left;
        }
        else{
            temp=temp->right;
        }

    }
    return NULL;
}

void treemap_clear(treemap_t *tree){
    node_remove_all(tree->root);
    tree->root=NULL;
    
}

void node_remove_all(tmnode_t *cur){

    if(cur==NULL){
        return;
    }
    node_remove_all(cur->left);
    node_remove_all(cur->right);
    
    free(cur);
}

int treemap_size(treemap_t *tree){
    return node_count_all(tree->root);
}

int node_count_all(tmnode_t *cur){
    if(cur==NULL){
        return 0;
    }
    return node_count_all(cur->left)+node_count_all(cur->right)+1;
    
}

void treemap_print_revorder(treemap_t *tree){
    node_print_revorder(tree->root,0);
}

void node_print_revorder(tmnode_t *cur, int indent){
    if(cur==NULL){
        return;
    }
    node_print_revorder(cur->right,indent+2);
    printf("%*s%s -> %s\n",indent,"",cur->key,cur->val);
    node_print_revorder(cur->left,indent+2);
    
}

void treemap_print_preorder(treemap_t *tree){
    node_write_preorder(tree->root,NULL,0);
}

void treemap_save(treemap_t *tree, char *fname){

    FILE *file = fopen(fname, "w");

    if(file==NULL){
        printf("ERROR: could not open file '%s'\n",fname);
        return;
    }
    node_write_preorder(tree->root,file,0);
    fclose(file);
}

void node_write_preorder(tmnode_t *cur, FILE *out, int depth){
    if(cur==NULL){
        return;
    }

    if(out!=NULL){
        fprintf(out,"%*s%s %s\n",depth*2,"",cur->key,cur->val);
    }
    else{
        printf("%*s%s %s\n",depth*2,"",cur->key,cur->val);
    }
    node_write_preorder(cur->left,out,depth+1);
    node_write_preorder(cur->right,out,depth+1);

}

int treemap_load(treemap_t *tree, char *fname ){

    FILE *file = fopen(fname, "r");

    if(file==NULL){
        printf("ERROR: could not open file '%s'\n",fname);
        return 0;
    }

    treemap_clear(tree);
    char key[96];
    char val[96];
    int ret=fscanf(file,"%s %s",key,val);
    
    while(ret!=EOF){
        treemap_add(tree,key,val);
        ret=fscanf(file,"%s %s",key,val);
    }
    return 1;
}
