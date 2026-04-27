#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <linux/kernel.h>
#include <sys/syscall.h>
#include "421structs.h"

// useing the mailbox actual number assigned!
#define mailbox_create 600
#define mailbox_destroy 601
#define mailbox_add 602
#define mailbox_get 603

const char greenColor[] = "\033[32m";
const char redColor[] = "\033[31m";
const char resetColor[] = "\033[0m";

const int mailboxOneID = 1;
const int mailboxTwoID = 2;
const int mailboxThreeID = 3;
	
long mailbox_create_syscall(int bid) {
    return syscall(mailbox_create, bid);
}
long mailbox_destroy_syscall(int bid) {
	return syscall(mailbox_destroy, bid);
}
long mailbox_add_syscall(int bid, message_421_t* message) {
    return syscall(mailbox_add, bid, message);
}
long mailbox_get_syscall(message_421_t* dest) {
	return syscall(mailbox_get, dest);
}

int test_mailbox_create_NormalCase() {
    /* Commented out prints are for debugging */

	//printf("Creating Mailbox 1\n");
	if (mailbox_create_syscall(mailboxOneID) != 0) {
		return -1;
	}
	//printf("Creating Mailbox 2\n");
	if (mailbox_create_syscall(mailboxTwoID) != 0) {
		return -1;
	}
	//printf("Creating Mailbox 3\n\n");
	if (mailbox_create_syscall(mailboxThreeID) != 0) {
		return -1;
	}

    mailbox_destroy_syscall(mailboxOneID);
    mailbox_destroy_syscall(mailboxTwoID);
    mailbox_destroy_syscall(mailboxThreeID);

   	return 0;
}

int test_mailbox_create_EPERM() {
    /* Commented out prints are for debugging */

	//printf("Creating Mailbox 1\n");
	if (mailbox_create_syscall(mailboxOneID) != 0) {
		return -1;
	}
	//printf("Creating Mailbox 2 with the same BID as Mailbox 1\n");
	if (mailbox_create_syscall(mailboxOneID) == 0) {
		return -1;
	}
    //printf("Creating Mailbox 3 with the bid being -1\n");
    if (mailbox_create_syscall(-1) == 0) {
		return -1;
	}

    // Destroying used mailbox when test is done
    mailbox_destroy_syscall(mailboxOneID);
    return 0;
}

int test_mailbox_destroy_NormalCase() {
    /* Commented out prints are for debugging */
    mailbox_create_syscall(mailboxOneID);
    
    //printf("Destroying Mailbox 1\n");
	if (mailbox_destroy_syscall(mailboxOneID) != 0) {
		return -1;
	}

    return 0;
}

int test_mailbox_destroy_EPERM() {
    /* Commented out prints are for debugging */
    
    // Create message for Mailbox
    message_421_t myMessageOne = {NULL, 1, "M1: Mailbox 1"};
    struct message_421 getMessageOne;

    // Create Mailbox then add message in
    mailbox_create_syscall(mailboxOneID);
    mailbox_add_syscall(mailboxOneID, &myMessageOne);

    //printf("Destroying a Mailbox with a message:\n");
    if (mailbox_destroy_syscall(mailboxOneID) == EPERM) {
       // perror("Can't destroy Mailbox with message\n");
        
        // Destroy what is use for this test
        mailbox_get_syscall(&getMessageOne);
        mailbox_destroy_syscall(mailboxOneID);
        return 0;
    }

    return -1;
}

int test_mailbox_destroy_ENOENT() {
    /* Commented out prints are for debugging */

    //printf("Destroying a Mailbox that doesn't exist and bid less than 0 (Bid: -1): \n");
    if (mailbox_destroy_syscall(-1) == ENOENT) {
        //perror("Can't destroy Mailbox that doesn't exist or has a bid less than 0 \n");
        return 0;
    }

    return -1;
}

int test_mailbox_add_NormalCase() {
    /* Commented out prints are for debugging */

    // Create message
    message_421_t myMessageOne = {NULL, 1, "M1: Mailbox 1"};
    struct message_421 getMessageOne;

    mailbox_create_syscall(mailboxOneID);

    // For Mailbox 1
	//printf("Adding a message to Mailbox 1\n");
	if (mailbox_add_syscall(mailboxOneID, &myMessageOne) != 0) {
		return -1;
	}

    // Destroy what is used for this test
    mailbox_get_syscall(&getMessageOne);
    mailbox_destroy_syscall(mailboxOneID);

    return 0;
}

int test_mailbox_add_ENOENT() {
    /* Commented out prints are for debugging */
    message_421_t myMessageOne = {NULL, 1, "M1: Mailbox 1"};

	//printf("Adding a message to a Mailbox that doesn't exist with a bid number: -1 \n");
	if (mailbox_add_syscall(-1, &myMessageOne) == ENOENT) {
        //perror("Can't destroy Mailbox that doesn't exist or has a bid less than 0\n");
		return 0;
	}

    return -1;
}

int test_mailbox_add_EACCES() {
    /* Commented out prints are for debugging */
    
    // Create an ptr that it can't access
    void *testEACCES = (void *)-1; 
    struct message_421 getMessageOne;

    mailbox_create_syscall(mailboxOneID);

    // For Mailbox 1
	//printf("Adding a message to Mailbox 1 to test EACCES\n");
	if (mailbox_add_syscall(mailboxOneID, testEACCES) == EACCES) {
        //errno("The kernel is unable to access the user-space memory\n");
        // Can destroy mailbox since no message got add
        if (mailbox_destroy_syscall(mailboxOneID) == 0) {
            return 0;
        }
		
        return -1;
	}

    // Destroy what is used for this test
    mailbox_get_syscall(&getMessageOne);
    mailbox_destroy_syscall(mailboxOneID);

    return -1;
}

int test_mailbox_add_ENOMEM() {
    /* Commented out prints are for debugging */
	
    //printf("Creating a valid Mailbox 1\n");
    mailbox_create_syscall(mailboxOneID);

    //printf("Checking if ENOMEM works by adding NULL to add_message syscall:\n");
    if (mailbox_add_syscall(mailboxOneID, NULL) == ENOMEM) {
        //perror("Kernel is unable to allocate space to copy the message into\n");
        
        // Destroy what is used for this test
        mailbox_destroy_syscall(mailboxOneID);
        return 0;    
    }

    // Destroy what is used for this test
    mailbox_destroy_syscall(mailboxOneID);
   	return -1;
}

int test_mailbox_add_EPERM() {
    /* Commented out prints are for debugging */

    message_421_t myMessageOne = {NULL, 1, "M1: Mailbox 1"};
    message_421_t myMessageCopy = {NULL, 1, "M1: Mailbox 1"};
    struct message_421 getMessageOne;

	//printf("Creating a valid Mailbox 1\n");
    mailbox_create_syscall(mailboxOneID);
    
    //printf("Adding a message to Mailbox 1 with Mid 1:\n");
    mailbox_add_syscall(mailboxOneID, &myMessageOne);

    //printf("Attempting to Add a message to Mailbox 1 with the same Mid 1:\n");
    if (mailbox_add_syscall(mailboxOneID, &myMessageCopy) == EPERM) {
        //perror("Can't Add message with the same Mid\n");
        mailbox_get_syscall(&getMessageOne);
        mailbox_destroy_syscall(mailboxOneID);
        return 0;    
    }

    mailbox_get_syscall(&getMessageOne);
    mailbox_destroy_syscall(mailboxOneID);
   	return -1;
}

int test_mailbox_add_EIO() {
    /* Commented out prints are for debugging */

    message_421_t myMessageOne = {NULL, 1, {'\0'}};
    struct message_421 getMessageOne;

	//printf("Creating a valid Mailbox 1\n");
    mailbox_create_syscall(mailboxOneID);
    
    //printf("Attempting to Add a message to Mailbox 1 with no data:\n");
    if (mailbox_add_syscall(mailboxOneID, &myMessageOne) == EIO) {
        //perror("The message has no data associated with it\n");
        mailbox_destroy_syscall(mailboxOneID);
        return 0;    
    }

    mailbox_get_syscall(&getMessageOne);
    mailbox_destroy_syscall(mailboxOneID);
   	return -1;
}

int test_mailbox_get_NormalCase() {
    /* Commented out prints are for debugging */

    char messagesArr[11] = {'0', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'};
    int messageCounter = 1;
    int mailboxBid = 1;

    //printf("Testing mailbox_get_syscall Normal Case:\n");
    
    //printf("Creating 5 Mailboxes:\n");
    for (int i = 1; i < 6; i++) {
        //printf("Creating Mailbox %i\n", i);
        if (mailbox_create_syscall(i) != 0) {
            perror("One of the mailbox has failed to be created! \n");
            return -1;
        }
    }
    //printf("\n");
    //printf("Adding 10 messages to each mailbox! \n");
    //printf("\n");
    for (int i = 1; i < 11; i++) {
        message_421_t tempMessageNode = { NULL, i, {messagesArr[i]} };
        
        for (int j = 1; j < 6; j++) {
          if (mailbox_add_syscall(j, &tempMessageNode) != 0) {
            perror("Failed to add message to one of the mailbox!\n");
            return -1;
          }
        }
    }

    //printf("Getting all messages from each mailbox: \n");
    for (int i = 1; i < 51; i++) {
        struct message_421 getMessageOne;
        if (mailbox_get_syscall(&getMessageOne) != 0) {
            perror("Failed to get message from one of the mailbox!\n");
            return -1;
        }

        if (messageCounter > 10 ) {
            //printf("\n");
            messageCounter = 1;
            mailboxBid += 1;
        }

        messageCounter++;

      //printf("Mailbox Bid: %i Get_Mid: %i Get_Message: %s \n", mailboxBid, getMessageOne.mid, getMessageOne.data);
    }

    for (int i = 1; i < 6; i++) {
        if (mailbox_destroy_syscall(i) != 0) {
            perror("One of the mailbox has failed to be destroyed! \n");
            return -1;
        }
    }

    return 0;
}

int test_mailbox_get_ENOENT() {
    /* Commented out prints are for debugging */

    struct message_421 getMessageOne;

    //printf("Calling mailbox_get_syscall with no mailbox in the application context\n");
    if (mailbox_get_syscall(&getMessageOne) == ENOENT) {
        //perror("No Mailbox in the application context\n");
    }
    else {
        return -1;
    }

    //printf("Calling mailbox_get_syscall with no message on any mailbox:\n");
    //printf("Creating three mailbox with no message in them\n");
    
    mailbox_create_syscall(mailboxOneID);
    mailbox_create_syscall(mailboxTwoID);
    mailbox_create_syscall(mailboxThreeID);

    if (mailbox_get_syscall(&getMessageOne) == ENOENT) {
        //perror("There are no messages in any mailbox\n");
        
        // Destroy what is used for this test
        mailbox_destroy_syscall(mailboxOneID);
        mailbox_destroy_syscall(mailboxTwoID);
        mailbox_destroy_syscall(mailboxThreeID);
        
        return 0;
    }

    // Destroy what is used for this test
    mailbox_destroy_syscall(mailboxOneID);
    mailbox_destroy_syscall(mailboxTwoID);
    mailbox_destroy_syscall(mailboxThreeID);
   	
    return -1;
}

int test_mailbox_get_EPERM() {
    // Create an ptr that it can't access
    void *testEPERM = (void *)-1; 
    struct message_421 getMessageOne;
    message_421_t myMessageOne = {NULL, 1, "M1: Mailbox 1"};

    mailbox_create_syscall(mailboxOneID);
    mailbox_add_syscall(mailboxOneID, &myMessageOne);

    if (mailbox_get_syscall(testEPERM) == EPERM) {
        //perror("the kernel was unable to copy the message to user-space\n");
        
        // Destroy what is used for this test
        mailbox_get_syscall(&getMessageOne);
        mailbox_destroy_syscall(mailboxOneID);
        
        return 0;
    }

    // Destroy what is used for this test
    mailbox_get_syscall(&getMessageOne);
    mailbox_destroy_syscall(mailboxOneID);
    
    return -1;
}

int main() {
    printf("\n");
    printf("Running test_program:\n");
    /* Test Cases for Mailbox Create Syscall */
	if (test_mailbox_create_NormalCase() == 0) {
		printf("[%sPASS%s]: test_mailbox_create_NormalCase \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_create_NormalCase \n", redColor, resetColor);
	}

    if (test_mailbox_create_EPERM() == 0) {
		printf("[%sPASS%s]: test_mailbox_create_EPERM \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_create_EPERM \n", redColor, resetColor);
	}

    /* Test Cases for Mailbox Destroy Syscall */
    if (test_mailbox_destroy_NormalCase() == 0) {
		printf("[%sPASS%s]: test_mailbox_destroy_NormalCase \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_destroy_NormalCase \n",redColor, resetColor);
	}

    if (test_mailbox_destroy_EPERM() == 0) {
		printf("[%sPASS%s]: test_mailbox_destroy_EPERM \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_destroy_EPERM \n", redColor, resetColor);
	}

    if (test_mailbox_destroy_ENOENT() == 0) {
		printf("[%sPASS%s]: test_mailbox_destroy_ENOENT \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_destroy_ENOENT \n", redColor, resetColor);
	}

    /* Test Cases for Mailbox Add Syscall */
    if (test_mailbox_add_NormalCase() == 0) {
		printf("[%sPASS%s]: test_mailbox_add_NormalCase \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_add_NormalCase \n", redColor, resetColor);
	}
    
    if (test_mailbox_add_ENOENT() == 0) {
		printf("[%sPASS%s]: test_mailbox_add_ENOENT \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_add_ENOENT \n", redColor, resetColor);
	}
    
    if (test_mailbox_add_EACCES() == 0) {
		printf("[%sPASS%s]: test_mailbox_add_EACCES \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_add_EACCES \n", redColor, resetColor);
	}

    if (test_mailbox_add_ENOMEM() == 0) {
		printf("[%sPASS%s]: test_mailbox_add_ENOMEM \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_add_ENOMEM \n", redColor, resetColor);
	}

    if (test_mailbox_add_EPERM() == 0) {
		printf("[%sPASS%s]: test_mailbox_add_EPERM \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_add_EPERM \n", redColor, resetColor);
	}

    if (test_mailbox_add_EIO() == 0) {
		printf("[%sPASS%s]: test_mailbox_add_EIO \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_add_EIO \n", redColor, resetColor);
	}

    /* Test Cases for Mailbox Get Syscall */
    if (test_mailbox_get_NormalCase() == 0) {
		printf("[%sPASS%s]: test_mailbox_get_NormalCase \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_get_NormalCase \n", redColor, resetColor);
	}

    if (test_mailbox_get_ENOENT() == 0) {
		printf("[%sPASS%s]: test_mailbox_get_ENOENT \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_get_ENOENT \n", redColor, resetColor);
	}

    if (test_mailbox_get_EPERM() == 0) {
		printf("[%sPASS%s]: test_mailbox_get_EPERM \n", greenColor, resetColor);
	}
	else {
		printf("[%sFAILURE%s]: test_mailbox_get_EPERM \n", redColor, resetColor);
	}
    
	return 0;
}