#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>
#include <linux/errno.h>
#include "421structs.h"

mail_app_context_421_t application;

/**
 * Syscall to create a mailbox.
 * Parameters:
 * - bid:     the Box ID.
 *
 * Return Values:
 *
 * - EPERM:   the supplied Box ID is less than zero OR the given Box ID is already in use.
 * - EIO:     memory was unable to be allocated for the new mailbox.
 * - 0:       the mailbox was successfully added to the application.
 */
SYSCALL_DEFINE1(application_create_mailbox, int, bid) {
  mailbox_421_t* m_head = application.mailboxes;
  mailbox_421_t* temp = m_head;
  mailbox_421_t* newNode = NULL;
  mailbox_421_t* test = NULL; // For debugging purposes

  if (bid < 0) {
    return EPERM;
  }

  if (m_head == NULL) {
    // Create a new Node, then when that new node has been created, assign it to the head of the list;
    newNode = (mailbox_421_t*)kmalloc(sizeof(mailbox_421_t),GFP_KERNEL);
    newNode->bid = bid;
    newNode->head = NULL;
    newNode->next = NULL;

    // This should add to the head of the list
    application.mailboxes = newNode;

    /* For debugging purposes */
    printk("Testing Mailbox Create with m_head == NULL: \n");
    printk("Bid: %d\n", application.mailboxes->bid);
    /* Debugging section ends */

    return 0;
  }
  else {
    while (temp != NULL) {
        if (temp->bid == bid) {
          return EPERM;
        }

        temp = temp->next;
    }

    temp = m_head;

    // Iterate through an already populated link list, take O(n)
    // If ever detect the same id throw out an error
    while (temp->next != NULL) {
      temp = temp->next;
    }

    // This should create a new Node then assign it to the end of the list'
    newNode = (mailbox_421_t*)kmalloc(sizeof(mailbox_421_t), GFP_KERNEL);
    newNode->bid = bid;
    newNode->head = NULL;
    newNode->next = NULL;

    // Add to the end of the list
    temp->next = newNode;
    temp = newNode;

    /* For debugging purposes */
    test = application.mailboxes;

    printk("Testing Mailbox Create with m_head != NULL:\n");

    while (test != NULL) {
      printk("Bid: %d\n", test->bid);
      test = test->next;
    }
    printk("NULL!\n");

    /* Debugging section ends */

    return 0;
  }

  return EPERM;
}

/**
 * Syscall to destroy a mailbox.
 * Parameters:
 * - bid:     the Box ID.
 *
 * Return Values:
 *
 * - ENOENT:  the supplied Box ID is less than zero OR there is no mailbox with the given Box ID.
 * - EPERM:   assuming a mailbox was found, the mailbox still has messages within it.
 * - 0:       the mailbox was successfully added to the application.
 */
SYSCALL_DEFINE1(application_destroy_mailbox, int, bid) {
  mailbox_421_t* temp = application.mailboxes;
  mailbox_421_t* target = NULL;
  mailbox_421_t* test = NULL; // For debugging purposes

  if (bid < 0 || application.mailboxes == NULL) {
    return ENOENT;
  }

  if (temp->bid == bid) {
    // If them has message can't delete
    if (temp->head != NULL) {
      return EPERM;
    }

    // Make the target equal the head node then set temp to the second node in the list
    target = temp;
    temp = temp->next;

    // Set the first node pointing to NULL
    target->next = NULL;

    // Set the new head node to the second Node and then delete target node
    application.mailboxes = temp;
    kfree(target);

    target = NULL;
    temp = NULL;

    /* For debugging purposes */
    test = application.mailboxes;

    printk("Testing Mailbox Destroy:\n");

    while (test != NULL) {
      printk("Bid: %d\n", test->bid);
      test = test->next;
    }
    printk("NULL!\n");
    test = NULL;
    /* Debugging section ends */

    return 0;
  }
  else {
    // Temp is assigned to the head of the list, iterate to find the specfied bid, O(n)
    while (temp != NULL) {
      // Is temp ID == to specfied Bid
      if (temp->bid == bid) {
        target = temp;
        break;
      }

      // Iterate the list
      temp = temp->next;
    }

    // Checks if there is a message or a mailbox doesn't exist
    if (target == NULL) {
      return ENOENT;
    }
    if (target->head != NULL) {
      return EPERM;
    }

    // Check to see if the target bid has been found and has no messages
    if (target->bid == bid) {

      /* SET UP */

      temp = application.mailboxes; // Reset temp to be on the head of the list again to iterate the list again
      while (temp->next != target) { // Iterate the list and stop before you hit the target node
        temp = temp->next;
      }

      /* SET UP OVER! */

      /* Deletion process */
      temp->next = NULL;
      temp->next = target->next; // The node before the target node will not point to target anymore and point to other node after it
      temp = target->next;

      target->next = NULL; // You will remove target from pointing to any nodes
      kfree(target); // Delete node
      target = NULL;
      temp = NULL;

      /* For debugging purposes */
      test = application.mailboxes;

      printk("Testing Mailbox Destroy:\n");

      while (test != NULL) {
        printk("Bid: %d\n", test->bid);
        test = test->next;
      }
      printk("NULL!\n");
      test = NULL;

      /* Debugging section ends */

      return 0;
    }
  }

  return ENOENT;
}

/**
 * Syscall to add a message to a given mailbox. 
 * Parameters:
 * - bid:     the Box ID to add the given message to.
 * - message: the ENTIRE message structure, as a void pointer, from the user-space caller; to be added.
 *
 * Return Values:
 *
 * - ENOENT:  the supplied Box ID is less than zero OR there is no mailbox with the given Box ID.
 * - EACCES:  the kernel is unable to access the user-space memory.
 * - ENOMEM:  the kernel is unable to allocate space to copy the message into.
 * - EPERM:   assuming a mailbox was found, the mailbox already has a message with the messages' ID (mid) 
 * - EIO:     the message has no data associated with it.
 * - 0:       the new message was successfully added to the desired mailbox.
 */
SYSCALL_DEFINE2(application_add_message, int, bid, void* __user, message) {
  mailbox_421_t* curr = application.mailboxes;
  mailbox_421_t* targetNode = NULL;
  message_421_t* messageHead = NULL;
  message_421_t* messageCurr = NULL;
  message_421_t* tempNode = NULL;
  message_421_t* validationNode = (message_421_t*)kmalloc(sizeof(message_421_t),GFP_KERNEL);
  message_421_t* test = NULL; // For debugging purposes
 

  if (access_ok(message, sizeof(*validationNode)) == 0) {
    return EACCES;
  }
  if (copy_from_user(validationNode, message, sizeof(*validationNode)) != 0) {
    kfree(validationNode);
    return ENOMEM;
  }
  kfree(validationNode);

  if (bid <= 0 || ((struct message_421 *)message)->mid <= 0 || application.mailboxes == NULL) {
    return ENOENT;
  }
  if (((struct message_421 *)message)->data[0] == '\0') {
    return EIO;
  }


  if (curr->bid == bid) {
    targetNode = curr;
    messageHead = targetNode->head;
    messageCurr = messageHead;
  }
  else {
    // Take current node to target
    while (curr != NULL) {
      if (curr->bid == bid) {
        targetNode = curr;
        messageHead = targetNode->head;
        messageCurr = messageHead;
      }
      curr = curr->next;
    }
    if (targetNode == NULL) {
      return ENOENT;
    }
  }

  if (targetNode->bid == bid) {
    if (messageHead == NULL) {
      tempNode = (message_421_t*)kmalloc(sizeof(message_421_t),GFP_KERNEL);

      if (copy_from_user(tempNode, message, sizeof(*tempNode)) != 0) {
        return ENOMEM;
      }

      targetNode->head = tempNode;

      /* For debugging purposes */
      printk("Testing Add Message with m_head == NULL: \n");
      printk("Mid: %d Message: %s\n", targetNode->head->mid, targetNode->head->data);
        
      if (targetNode->head->next != NULL) {
        printk("Mid: %d Message: %s\n", targetNode->head->next->mid, targetNode->head->next->data);
      }
        
      /* Debugging section ends */

      return 0;
    }
    else if (messageHead != NULL) {
      while (messageCurr != NULL) {
        if (messageCurr->mid == ((struct message_421 *)message)->mid) {
          return EPERM;
        }

        messageCurr = messageCurr->next;
      }

      messageCurr = targetNode->head;

      while (messageCurr->next != NULL) {
        messageCurr = messageCurr->next;
      }

      // Add to the end of the list
      tempNode = (message_421_t*)kmalloc(sizeof(message_421_t),GFP_KERNEL);
      if(copy_from_user(tempNode, message, sizeof(*tempNode)) != 0) {
        return ENOMEM;
      }
      
      messageCurr->next = tempNode;
      messageCurr = tempNode;

      /* For debugging purposes */
      test = messageHead;

      printk("Testing Add Message with m_head != NULL:\n");

      while (test != NULL) {
        printk("Mid: %d Message: %s\n", test->mid, test->data);   
        test = test->next;
      }
      printk("NULL!\n");

      /* Debugging section ends */

      return 0;
    }
  }

  return ENOENT;
}


/**
 * Syscall to destroy a mailbox.
 * Parameters:
 * - dest: the user-space pointer to copy the found message into. 
 *
 * Return Values:
 *
 * - ENOENT:  there are no mailboxes in the application context OR there are no messages within any box.
 * - EPERM:   the kernel was unable to copy the message to user-space.
 * - 0:       a message was found and copied to user-space.
 */
SYSCALL_DEFINE1(application_get_message, void* __user, dest) {
  mailbox_421_t* curr = application.mailboxes;
  mailbox_421_t* lowestMailBid = NULL;
  message_421_t* messageHead = NULL;
  message_421_t* messageSecondNode = NULL;
  message_421_t* getNewHeadNode = NULL;
  message_421_t* test = NULL; // For debugging purposes
  int currentLowestBid = application.mailboxes->bid;
  
  if (application.mailboxes == NULL) {
    return ENOENT;
  }

  // Iterate the link list O(n) to get the lowest Bid that has a message
  while (curr != NULL) {
    if (curr->bid <= currentLowestBid) {
      if (curr->head != NULL) {
        currentLowestBid = curr->bid;
        lowestMailBid = curr;
      }
      else if (curr->next != NULL) {
        currentLowestBid = curr->next->bid;
      }
    }

    curr = curr->next;
  }

  // This will detect if there is no message on any of the mailbox
  if (lowestMailBid == NULL) {
    return ENOENT;
  }

  // Test to see if it the lowest bid in mailbox
  printk("Current Bid: %i\n", lowestMailBid->bid);  /* For debugging purposes */

  // Get head of the Link list
  messageHead = lowestMailBid->head;

  // Get Second Node of the link list
  messageSecondNode = messageHead->next;

  // Update the head of the link list to have the next pointer point to NULL
  messageHead->next = NULL;

  // Assign the Second Node as the new Head of the link list
  lowestMailBid->head = messageSecondNode;

  /* For debugging purposes */
  test = lowestMailBid->head;

  if (test != NULL) {
    printk("Testing Get Message:\n");

    while (test != NULL) {
      printk("Mid: %d Message: %s\n", test->mid, test->data);
      test = test->next;
    }
    printk("NULL!\n");
  }
  else {
    printk("Testing Get Message:\n");
    printk("Status: NULL\n");
  }

  /* Testing to see if message head is extracted */
  printk("Old Head -> Mid: %d Message: %s\n", 
  messageHead->mid, messageHead->data);   
  /* Debugging section ends */

  // Assign dest to the Old Head of the list
  if (copy_to_user(dest, messageHead, sizeof(*messageHead)) != 0) {
    getNewHeadNode = lowestMailBid->head;
    messageHead->next = getNewHeadNode;
    lowestMailBid->head = messageHead;
    return EPERM;
  }

  kfree(messageHead);
  messageHead = NULL;

  return 0;
}
