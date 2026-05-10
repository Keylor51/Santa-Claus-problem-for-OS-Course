#include <stdio.h>
#include <pthread.h>   // Thread
#include <semaphore.h> // Semaphore
#include <unistd.h>    // sleep function
#include <stdlib.h>    // rand function

// Count of waiting reindeer and elves
int reindeer_count = 0; // reindeer_count is number of reindeer waiting for Santa
int elf_count = 0;  // elf_count is used to count the number of elves waiting for Santa, it is incremented when an elf has a problem and decremented when Santa helps the elves
int Delivery = 6; // after 6 times sleigh is prepared, santa will stop working

sem_t santa_sem;    // Semaphore for Santa
sem_t reindeer_sem; // Semaphore for reindeer
sem_t elf_sem;      // Semaphore for elves
sem_t elf_lmt;      // Semaphore for limit the number of elves waiting for Santa
sem_t mutex;        // Semaphore for mutual exclusion
// REINDEER THREAD
void *Reindeer(void *arg)
{
    while (1)
    { // Loop for simulating
        /*
        // slow down the reindeer thread to make the output more readable
        // if we dont sleep, the reindeer threads will run too fast
        // we stuck in an infinite loop of reindeer threads waking up santa and santa waking up reindeer threads
        */
        sleep(3);         // slow down the reindeer thread to make the output more readable
        sem_wait(&mutex); // Lock mutex to update reindeer count
        reindeer_count++; // increament reindeer
        if (reindeer_count == 9)
        {                         // If all 9 reindeer are ready
            sem_post(&santa_sem); // Wake up Santa
        }
        sem_post(&mutex);        // Unlock mutex
        sem_wait(&reindeer_sem); // Wait until Santa is ready
    }
}

// ELF THREAD
void *Elf(void *arg)
{
    int id = *(int *)arg; // Get the ID
    while (1)
    { // loop for simulating
        /*
        // slow down the elf thread to make the output more readable
        // if we dont sleep, the elf threads will run too fast
        // we stuck in an infinite loop of elf threads waking up santa and santa waking up elf threads
        */
        sleep(2); // slow down the elf thread to make the output more readable
        // Randomly determine if the elf has a problem
        if (id % 2 != 0) 
        {        
            // out of service : to keep the output more readable         
            // If the elf does not have a problem, it will continue working happily without needing Santa's help
            // printf("Elf %d is working happily and doesn't need help.\n", id);
        }
        else
        {

            sem_wait(&elf_lmt); // Wait if there are already 3 elves waiting for Santa
            sem_wait(&mutex);   // Lock mutex to update elf count
            elf_count++;        // increament elf
            if (elf_count == 3) // If 3 elves have problems, wake up Santa
            {
                // wake up santa and keep the mutex and elf_lmt locked until santa is ready to help the elves
                sem_post(&santa_sem); // Wake up Santa
            }
            // If less than 3 elves are waiting, release the mutex and elf_lmt to allow other elves to wait for Santa
            sem_post(&mutex);   // Unlock mutex
            sem_wait(&elf_sem); // Allow another elf to wait for Santa if not waking up Santa

            sem_post(&elf_lmt); // Allow another elf to wait for Santa
        }
    }
}
// SANTA CLAUS THREAD +++
void *Santa(void *arg)
{
    while (1)
    {                         // loop for simulating
        sem_wait(&santa_sem); // wait until Santa is woken up by either reindeer or elves
        sem_wait(&mutex);     // Lock mutex to check counts
        if (reindeer_count == 9)
        { // If all 9 reindeer are ready
            printf("Santa is preparing the sleigh\n");
            for (int i = 0; i < 9; i++)
            {
                sem_post(&reindeer_sem); // Let all reindeer know Santa is ready ++
            }
            reindeer_count = 0;  // Reset reindeer count
            Delivery--;        // Decrease Santa's work
            if (Delivery == 0) // If Santa has prepared the sleigh 6 times, he will stop working
            {
                printf("Santa is done for the season!\n");
                sem_post(&mutex); // Unlock mutex before exiting
                exit(0);          // Exit the loop and end the thread
            }
        }
        else if (elf_count == 3)
        { // If 3 elves have problems
            printf("Santa is helping the elves\n");
            for (int i = 0; i < 3; i++)
            {
                sem_post(&elf_sem); // Let all elves know Santa is ready ++
            }
            elf_count = 0; // Reset elf count
        }
        sem_post(&mutex); // Unlock mutex
    }
}
// MAIN FUNCTION
int main()
{
    // Initialize semaphores
    sem_init(&santa_sem, 0, 0);
    sem_init(&reindeer_sem, 0, 0);
    sem_init(&elf_sem, 0, 0);
    sem_init(&elf_lmt, 0, 3); // Limit to 3 elves waiting for Santa
    sem_init(&mutex, 0, 1); // Mutex for critical sections (2 )
    // Creates P-Threads
    pthread_t santa_thread; 
    pthread_t reindeer_threads[9]; 
    pthread_t elf_threads[10];

    // SANTA
    pthread_create(&santa_thread, NULL, Santa, NULL);
    // REINDEER
    for (int i = 0; i < 9; i++)
    {
        pthread_create(&reindeer_threads[i], NULL, Reindeer, NULL);
    }
    // ELVES
    int elf_ids[10];
    for (int i = 0; i < 10; i++)
    {
        elf_ids[i] = i; // Assign unique ID to each elf for better output readability
        pthread_create(&elf_threads[i], NULL, Elf, &elf_ids[i]);
    }

    // Wait for threads to finish in this simulation
    //  SANTA
    pthread_join(santa_thread, NULL);
    // REINDEER
    for (int i = 0; i < 9; i++)
    {
        pthread_join(reindeer_threads[i], NULL);
    }
    // ELVES
    for (int i = 0; i < 10; i++)
    {
        pthread_join(elf_threads[i], NULL);
    }

    // clean up
    sem_destroy(&santa_sem);
    sem_destroy(&reindeer_sem);
    sem_destroy(&elf_sem);
    sem_destroy(&elf_lmt);
    sem_destroy(&mutex);

    return 0;
}