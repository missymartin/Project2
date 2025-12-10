#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/sem.h>
#include <time.h>


//global varibles to use signal for cleanup
int ShmID = -1;
int SemID = -1;

//add sem union
union semun{
  int val;
  struct semid_ds *buf;
  unsigned short *array;
};

//intilize the up and down operations
void sem_Wait(int semid){ //
struct sembuf sb;
sb.sem_num = 0;
sb.sem_op = -1; //count down to wait
sb.sem_flg = 0;
if(semop(semid, &sb, 1)<0){
  perror("semop wait error");
  exit(1);
};
}

void sem_Post(int semid){ //
struct sembuf sb;
sb.sem_num = 0;
sb.sem_op = 1; //count up for signal
sb.sem_flg = 0;
if(semop(semid, &sb, 1)<0){
  perror("semop wait error");
  exit(1);
};
}
//cleanup helper function but not needed for infinte looping, added due to autograder
void cleanup_handler(int sig){
  //remove semaphore
  if(SemID != -1){
    if(semctl(SemID, 0, IPC_RMID) < 0){
      perror("semctl IPC_RMID error");
    }else{
      printf("Semaphore removed successfully\n");
    }
  }
  if(ShmID != -1){
    if(shmctl(ShmID, IPC_RMID) < 0){
      perror("semctl IPC_RMID error");
    }else{
      printf("Shared memory removed successfully\n");
    }
  }
  exit(0);
}

void  ChildProcess(int *, int);
int  main(int  argc, char *argv[])
{
     int    *ShmPTR;
     pid_t  pid;
     int    status;

     //graceful cleanup setup but not needed for infinite looping
     signal(SIGINT, cleanup_handler);

     //randomize pid
     srand(time(NULL)^getpid());

     //create shared bank mem
     ShmID = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
     if (ShmID < 0) {
          printf("*** shmget error (parent) ***\n");
          exit(1);
     }
     printf("Dad has created shared memory for Bank Account...\n");

//attach shared bank mem
     ShmPTR = (int *) shmat(ShmID, NULL, 0);
     if (ShmPTR == (int*) -1) {
          printf("*** shmat error (parent) ***\n");
          exit(1);
     }
     printf("Dad has attached the shared memory...\n");

//semaphore synchronization

     SemID = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
     if(SemID < 0){
         printf("*** semget error (parent) ***\n");
          exit(1);
     }
     union semun arg;
     arg.val = 1;
     if (semctl(SemID, 0, SETVAL, arg) < 0) {
     printf("*** semctl error (parent) ***\n");
     exit(1);
     }
     printf("Dad has creates semaphore...\n");

     *ShmPTR = 0;
     
     printf("Dad has filled initialized Bank Account ($%d) shared memory...\n",
            *ShmPTR);

     printf("Dad is about to fork a child process...\n");
     pid = fork();
     if (pid < 0) {
          printf("*** fork error (parent) ***\n");
          exit(1);
     }
     else if (pid == 0) {
          
          ChildProcess(ShmPTR,SemID);
          exit(0);
     }
     // dear old dad
     while (1) {
          // step 1
          sleep(rand() %6);
          //step 2
          printf("Dear Old Dad: Attempting to Check Balance\n");
          //step 3
          int tryDeposit = (rand()% 2 == 0);

          if(tryDeposit){
               //open sem
               sem_Wait(SemID);
               //get bank account locally
               int localBalance = *ShmPTR;
              
               //closed sem
               if (localBalance < 100){
                    int amount = (rand() % 101);
                    if((amount % 2) == 0 && amount > 0){
                      localBalance += amount;

                      printf("Dear old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);

                      *ShmPTR = localBalance;
                        
                    }
                    else{printf("Dear old Dad: Doesn't have any money to give\n");}
                    }
               else{
                    printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);
               }
              sem_Post(SemID);
          }
          else{
               //open sem
               sem_Wait(SemID);
               //get bank account locally
               int localBalance = *ShmPTR;
               sem_Post(SemID);

               printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
          }
     }
     wait(&status);

     shmdt(ShmPTR);
     shmctl(ShmID, IPC_RMID,NULL);
     semctl(SemID, 0, IPC_RMID);

     return 0;
     }


void  ChildProcess(int *BankAccount, int SemID)
{

     while (1){
          //step1
          sleep(rand()%6);
          //step 2
          printf("Poor Student: Attempting to Check Balance\n");
          //step3
          int tryWithdraw = (rand()%2 == 0);
          if(tryWithdraw){
               //open sem
               sem_Wait(SemID);
               //get bank account locally
               int localBalance = *BankAccount;

               int need = rand() % 51;
               printf("Poor Student needs $%d\n", need);
          
              
               if(need <= localBalance){
                    localBalance -= need;
                    printf("Poor Student: Withdraws $%d / Balance = $%d\n", need, localBalance);
               *BankAccount = localBalance;
               }
               else{
                    printf("Poor Student: Not Enough Cash ($%d)\n", localBalance);
               }
               
               sem_Post(SemID);
          }
          //step 4
          else{
               //open sem
               sem_Wait(SemID);
               //get bank account locally
               int localBalance = *BankAccount;
               sem_Post(SemID);
               printf("Poor Student: Last Checking Balance = $%d\n", localBalance);
          }
     }
     printf("Child is about to exit\n");
}    

