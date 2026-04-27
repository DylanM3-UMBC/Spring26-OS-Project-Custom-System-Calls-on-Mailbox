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

int testing_mailbox_create_syscall() {
	// Testing create mailbox when empty
	printf("Creating Mailbox 1\n");
	if (mailbox_create_syscall(mailboxOneID) != 0) {
		return -1;
	}
	printf("Creating Mailbox 2\n");
	if (mailbox_create_syscall(mailboxTwoID) != 0) {
		return -1;
	}
	printf("Creating Mailbox 3\n\n");
	if (mailbox_create_syscall(mailboxThreeID) != 0) {
		return -1;
	}

   	return 0;
}

int testing_mailbox_destory_syscall() {
	printf("Destroying Mailbox 1\n");
	if (mailbox_destroy_syscall(mailboxOneID) != 0) {
		return -1;
	}
	printf("Destroying Mailbox 2\n");
	if (mailbox_destroy_syscall(mailboxTwoID) != 0) {
		return -1;
	}
	printf("Destroying Mailbox 3\n\n");
	if (mailbox_destroy_syscall(mailboxThreeID) != 0) {
		return -1;
	}

   	return 0;
}

int testing_mailbox_add_syscall() {
	// M1 stand for message 1 and M2 stand for message 2
	message_421_t myMessageOne = {NULL, 1, "M1: Mailbox 1"};
	message_421_t myMessageTwo = {NULL, 2, "M2: Mailbox 1"};
	
	message_421_t myMessageThree = {NULL, 1, "M1: Mailbox 2"};
	message_421_t myMessageFour = {NULL, 2, "M2: Mailbox 2"};
	
	message_421_t myMessageFive = {NULL, 1, "M1: Mailbox 3"};
	message_421_t myMessageSix = {NULL, 2, "M2: Mailbox 3"};
	
	// For Mailbox 1
	printf("Adding two messages to Mailbox 1\n");
	if (mailbox_add_syscall(mailboxOneID, &myMessageOne) != 0 
	|| mailbox_add_syscall(mailboxOneID, &myMessageTwo) != 0) {
		return -1;
	}
	
	// For Mailbox 2
	printf("Adding two messages to Mailbox 2\n");
	if (mailbox_add_syscall(mailboxTwoID, &myMessageThree) != 0 
	|| mailbox_add_syscall(mailboxTwoID, &myMessageFour) != 0) {
		return -1;
	}

	// For Mailbox 3
	printf("Adding two messages to Mailbox 3\n\n");
	if (mailbox_add_syscall(mailboxThreeID, &myMessageFive) != 0 
	|| mailbox_add_syscall(mailboxThreeID, &myMessageSix) != 0) {
		return -1;
	}
	
	return 0;
}

int testing_mailbox_get_syscall() {
	// For Mailbox 1
	struct message_421 getMessageOne;
	struct message_421 getMessageTwo;
	
	// For Mailbox 2
	struct message_421 getMessageThree;
	struct message_421 getMessageFour;
	
	// For Mailbox 3
	struct message_421 getMessageFive;
	struct message_421 getMessageSix;

	printf("Getting first and second messages from Mailbox 1 (Called the get syscall 2 times): \n");
	if (mailbox_get_syscall(&getMessageOne) != 0) {
		return -1;
	}
	if (mailbox_get_syscall(&getMessageTwo) != 0) {
		return -1;
	}
	printf("\tGet_Mid: %i Get_Message: %s ", getMessageOne.mid, getMessageOne.data);
	printf("\tGet_Mid: %i Get_Message: %s\n\n", getMessageTwo.mid, getMessageTwo.data);

	printf("Getting first and second messages from Mailbox 2 (Called the get syscall 2 times): \n");
	if (mailbox_get_syscall(&getMessageThree) != 0) {
		return -1;
	}
	if (mailbox_get_syscall(&getMessageFour) != 0) {
		return -1;
	}
	printf("\tGet_Mid: %i Get_Message: %s ", getMessageThree.mid, getMessageThree.data);
	printf("\tGet_Mid: %i Get_Message: %s\n\n", getMessageFour.mid, getMessageFour.data);

	printf("Getting first and second messages from Mailbox 3 (Called the get syscall 2 times): \n");
	if (mailbox_get_syscall(&getMessageFive) != 0) {
		return -1;
	}
	if (mailbox_get_syscall(&getMessageSix) != 0) {
		return -1;
	}
	printf("\tGet_Mid: %i Get_Message: %s ", getMessageFive.mid, getMessageFive.data);
	printf("\tGet_Mid: %i Get_Message: %s\n\n", getMessageSix.mid, getMessageSix.data);

	return 0;
}

int main() {
	printf("Running main_program (proof-of-concept):\n");
	printf("\n");

    printf("Testing mailbox create syscall: \n");
	if (testing_mailbox_create_syscall() == 0) {
		printf("Mailbox Create Syscall has passed! \n");
	}
	else {
		printf("Mailbox Create Syscall has failed! \n");
	}

	printf("\n");

	printf("Testing mailbox add syscall: \n");
	if (testing_mailbox_add_syscall() == 0) {
		printf("Mailbox Add Syscall has passed! \n");
	}
	else {
		printf("Mailbox Add Syscall has failed! \n");
	}
	
	printf("\n");

	printf("Testing mailbox get syscall: \n");
	if (testing_mailbox_get_syscall() == 0) {
		printf("Mailbox Get Syscall has passed! \n");
	}
	else {
		printf("Mailbox Get Syscall has failed! \n");
	}

	printf("\n");

	printf("Testing mailbox destory syscall: \n");
	if (testing_mailbox_destory_syscall() == 0) {
		printf("Mailbox Destory Syscall has passed! \n");
	}
	else {
		printf("Mailbox Destory Syscall has failed! \n");
	}

	return 0;
}