#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <string.h> // For strerror()
#include <errno.h>  // For error codes

// Add mutex to account structure
typedef struct {
	int account_id;
	double balance;
	int transaction_count;
	pthread_mutex_t lock;   // Mutex for this account
} Account;


// Holds amount of accounts
#define NUM_ACCOUNTS  2
// Holds number of transactions each thread can do
const int TRANSACTIONS_PER_TELLER = 3;
// Decides how many threads can be active
const int NUM_THREADS = 6;
// Initial balance for each account
const int INITIAL_BALANCE = 1000;

// Global accounts array (Shared resource)
Account accounts[NUM_ACCOUNTS];


// Protected transaction
void deposit(int account_id, double amount){
	// Error checking. Locks if can
	if(pthread_mutex_lock(&accounts[account_id].lock) != 0) {
		perror("Failed to aquire lock");
		return;
	}
	
	// Critical section - only one thread can execute this at a time
	accounts[account_id].balance += amount;
	accounts[account_id].transaction_count++;
	// Unlocks the mutex lock
	pthread_mutex_unlock(&accounts[account_id].lock);
}

void withdraw(int account_id, double amount){
	// Checks if there is enough in the account to withdraw the amount desired
	if(accounts[account_id].balance < amount){
		printf("Account %d has less than %.2f. Please deposit more money before trying to withdraw.\n", accounts[account_id].account_id, amount);
		return;
	}
	// Error checking. Locks if can
	if(pthread_mutex_lock(&accounts[account_id].lock) != 0) {
		perror("Failed to aquire lock");
		return;
	}
	
	// Critical section - only one thread can execute this at a time
	accounts[account_id].balance -= amount;
	accounts[account_id].transaction_count++;
	// Unlocks the mutex lock
	pthread_mutex_unlock(&accounts[account_id].lock);
}


void transfer(int from_id, int to_id, double amount) {
	// Checks if there is enough in the account to transfer the amount desired
	printf("Thread %1d: Attempting transfer from %d to %d\n",(int)pthread_self(), from_id, to_id);

	// Error checking. Locks if can
	if(pthread_mutex_lock(&accounts[from_id].lock) != 0) {
		perror("Failed to aquire lock");
		return;
	}
	printf("Thread %1d: Locked account %d\n", (int)pthread_self(), from_id);

	// Simulate processing delay - gives other thread time to create deadlock
	usleep(100);  // Sleep for 100 microseconds

	printf("Thread %1d: Waiting for account %d\n", (int)pthread_self(), to_id);
	// Error checking. Locks if can
	if(pthread_mutex_lock(&accounts[to_id].lock) != 0) {
		perror("Failed to aquire lock");
		return;
	}

	// If we get here, no deadlock occured this time
	accounts[from_id].balance -= amount;
	accounts[to_id].balance += amount;

	// Unlocks the mutex locks
	pthread_mutex_unlock(&accounts[to_id].lock);
	pthread_mutex_unlock(&accounts[from_id].lock);
}


// Thread function
void* teller_thread(void* arg) {
	int teller_id = *(int*)arg + 1; // Cast void* to int* and dereference
	// Seed random number generator per thread
	unsigned int seed = time(NULL) + pthread_self();

	// Use rand_r() for thread-safe random numbers
	int random_account1 = rand_r(&seed) % NUM_ACCOUNTS;
	// Gives random_account2 a the other account than random_account1
	int random_account2;
	if(random_account1 == 0){
		random_account2 = 1;
	}
	else{
		random_account2 = 0;
	}
	printf("Initial balance Account %d: %.2f\n",accounts[random_account1].account_id, accounts[random_account1].balance);
	printf("Initial balance Account %d: %.2f\n",accounts[random_account2].account_id, accounts[random_account2].balance);

	// printf("Teller %d: Initial balance: %.2f\n", teller_id, accounts[random_account].balance);
	// Perform multiple transactions
	for(int i = 0; i < TRANSACTIONS_PER_TELLER; i++){
		clock_t start = clock();

		// Randomly decides what action to do
		// Set to always choose three so that deadlocks will always be simulated in transfers delete comment and 3; to make randomized
		int random_transaction = 3; // rand_r(&seed) % 3;
		// Option for deposit
		if(random_transaction == 1){
			printf("Teller %d: Transaction %d: Depositing 100.00\n", teller_id, i);
			deposit(random_account1, 100);
		}
		// Option for withdraw
		else if(random_transaction == 2){
			printf("Teller %d: Transaction %d: withdrawing 50.00\n", teller_id, i);
			withdraw(random_account1, 50);
		}
		// Option for transfers
		else{
			printf("Teller %d: Transaction %d: Transferring 250.00 from account %d to account %d\n", teller_id, i, accounts[random_account1].account_id, accounts[random_account2].account_id);
			transfer(random_account1,random_account2,250);
			printf("Teller %d: Transaction %d: Balance after transfer: \nAccount %d - %.2f\nAccount %d - %.2f", teller_id, i, accounts[random_account1].account_id, accounts[random_account1].balance,  accounts[random_account2].account_id, accounts[random_account2].balance);
		}
		clock_t end = clock();

		// Calculates time each transaction takes
		double time_spent = ((double)(end - start) / CLOCKS_PER_SEC) * 1000;
		printf("Teller %d: Transaction %d: Time spent on transaction %.2f ms\n", teller_id, i, time_spent);
		
		FILE *logfile; // Pointer to a log file
		// Opens the file to log information to
		logfile = fopen("phase3.log", "a");
		if(logfile == NULL){
			printf("Error: Could not open log file\n");
			return NULL;
		}
		if(random_transaction == 1){
			// Prints teller number, transaction number, and transaction type to log file
			fprintf(logfile,"[Teller %d: Transaction %d Deposit]\n", teller_id, i);
		}
		else if(random_transaction== 2){
			// Prints teller number, transaction number, and transaction type to log file
			fprintf(logfile,"[Teller %d: Transaction %d withdraw]\n", teller_id, i);
		}
		else{
			// Prints teller number, transaction number, and transaction type to log file
			fprintf(logfile,"[Teller %d: Transaction %d Transfer]\n", teller_id, i);
		}
		
		// Prints time taken to log file
		fprintf(logfile,"Time spent on transaction %.2f\n\n", time_spent);
		fclose(logfile);
	}

	printf("Teller %d: Account %d Final balance: %.2f\n", teller_id, accounts[random_account1].account_id,accounts[random_account1].balance);
	printf("Teller %d: Account %d Final balance: %.2f\n", teller_id, accounts[random_account2].account_id,accounts[random_account2].balance);
	return NULL;
}


int main(){
	// Creating threads (see Appendix \ref{sec:voidpointer} for void* explanation
	pthread_t threads[NUM_THREADS];
	int thread_ids[NUM_THREADS];

	// Initialize mutexes - MUST be done before creating threads!
	for(int i = 0; i < NUM_ACCOUNTS; i++) {
		pthread_mutex_init(&accounts[i].lock, NULL);
		accounts[i].account_id = i + 1;
		accounts[i].balance = INITIAL_BALANCE;
		accounts[i].transaction_count = 0;
	}
	
	// Creates threads
	for(int i = 0; i < NUM_THREADS; i++){
		thread_ids[i] = i;
		pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
	}

	// Wait for all threads to complete
	for(int i = 0; i <NUM_THREADS; i++){
		pthread_join(threads[i], NULL);
	}

	// Destroys mutex locks after use
	for(int i = 0; i < NUM_ACCOUNTS; i++){
		pthread_mutex_destroy(&accounts[i].lock);
	}

	printf("Final balance: %.2f\n", accounts[0].balance);
	return 0;
}
