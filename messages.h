#ifndef MESSAGES_H
#define MESSAGES_H

//GENERAL MESSAGES
#define NOT_SIGNED_IN_MESSAGE "User not logged in.\n"
#define NOT_REGISTERED_MESSAGE "Unknown user.\n"
#define WRONG_PASSWORD_MESSAGE "Incorrect password. You've been logged out.\n"
#define ALREADY_SIGNED_IN_MESSAGE "A user is logged in. Execute logout first.\n"
#define DS_UNEXPECTED_REPLY_MESSAGE "Unexpected reply received from the DS. Request not completed.\n"
#define DS_TIMEOUT_MESSAGE "No reply received from the DS. Request not completed.\n"
#define DS_TIMEOUT_RETRY_MESSAGE "No reply received from the DS. Retrying...\n"
#define DS_PROTOCOL_NOT_FOUND_MESSAGE "No such protocol found in the DS\n"

//CONNECTION MESSAGES
#define SOCKET_ERROR_MESSAGE "Could not create socket.\n"
#define SET_TIMEOUT_ERROR_MESSAGE "Could not set the socket timeout.\n"
#define UDP_CONNECT_ERROR_MESSAGE "UDP connection unsuccessful. \n"
#define TCP_CONNECT_ERROR_MESSAGE "TCP connection unsuccessful. \n"
#define SEND_UDP_ERROR_MESSAGE "Unsuccessful UDP send. \n"
#define RECV_UDP_ERROR_MESSAGE "Unsuccessful UDP receive. \n"
#define SEND_TCP_ERROR_MESSAGE "Unsuccessful TCP send. \n"
#define RECV_TCP_ERROR_MESSAGE "Unsuccessful TCP receive. \n"
#define ALLOCATION_ERROR_MESSAGE "Could not allocate memory for the reply. \n"
#define PEER_TIMEOUT_MESSAGE "No data received from the peer. Transfer not completed.\n"
#define PEER_CLOSED_MESSAGE "The peer closed the connection before sending the whole file.\n"
#define FILE_WRITE_ERROR_MESSAGE "Could not write the received file to disk.\n"
#define BIND_ERROR_MESSAGE "Could not open port %s for peers, it may already be in use.\n"
#define LISTEN_ERROR_MESSAGE "Could not listen for peers on port %s.\n"
#define ACCEPT_ERROR_MESSAGE "Could not accept a connection from a peer.\n"
#define SELECT_ERROR_MESSAGE "Could not wait for commands or peer connections.\n"
#define FORK_ERROR_MESSAGE "Could not create a process to serve a peer.\n"
#define PEER_REQUEST_TIMEOUT_MESSAGE "A peer connected but sent no request.\n"
#define FILE_READ_ERROR_MESSAGE "Could not read the requested file from disk.\n"

//LOGIN MESSAGES
#define LOGIN_SUCCESS_MESSAGE "Successful login.\n"
#define LOGIN_WRONG_PASSWORD_MESSAGE "Incorrect login attempt.\n"
#define LOGIN_NEW_USER_MESSAGE "New user registered.\n"
#define LOGIN_ERROR_MESSAGE "Error in the login operation.\n"

//LOGOUT MESSAGES
#define LOGOUT_SUCCESS_MESSAGE "Successful logout.\n"
#define LOGOUT_ERROR_MESSAGE "Error in the logout operation.\n"

//UNREGISTER MESSAGES
#define UNREGISTER_SUCCESS_MESSAGE "Successful unregister.\n"
#define UNREGISTER_NOT_LOGGED_OUT_MESSAGE "Must logout first.\n"
#define UNREGISTER_ERROR_MESSAGE "Error in the unregister operation.\n"

//PUBLISH MESSAGES
#define PUBLISH_SUCCESS_MESSAGE "Successful publication.\n"
#define PUBLISH_FAILED_MESSAGE "Unsuccessful publication.\n"
#define PUBLISH_ERROR_MESSAGE "Error in the publish operation.\n"

//REMOVE FILE MESSAGES
#define REMOVE_FILE_SUCCESS_MESSAGE "Successful file removal.\n"
#define REMOVE_FILE_NO_RESOURCES_MESSAGE "Resource not previously published by user.\n"
#define REMOVE_FILE_ERROR_MESSAGE "Error in the remove operation.\n"

//LIST FILE MESSAGES
#define LIST_FILE_NO_RESOURCES_MESSAGE "No published files found\n"
#define LIST_FILE_ERROR_MESSAGE "Error in the list operation.\n"

//VERSIONS MESSAGES
#define VERSIONS_NO_PEERS_MESSAGE "No peer is available for this file.\n"
#define VERSIONS_ERROR_MESSAGE "Error in the versions operation.\n"

//WHERE MESSAGES
#define WHERE_SUCCESS_MESSAGE "User %s shares %s at %s, port %s.\n"
#define WHERE_UNAVAILABLE_MESSAGE "That user is not currently sharing this file.\n"
#define WHERE_ERROR_MESSAGE "Error in the where operation.\n"

//GET MESSAGES
#define GET_REQUEST_MESSAGE "Requesting %s from user %s at %s, port %s...\n"
#define GET_SUCCESS_MESSAGE "File %s received from user %s (%zu bytes), stored at %s/%s.\n"
#define GET_PEER_UNAVAILABLE_MESSAGE "User %s is not sharing this file right now.\n"
#define GET_ERROR_MESSAGE "User %s reported an error in the get request.\n"
#define GET_PEER_PROTOCOL_NOT_FOUND_MESSAGE "User %s did not recognise the get request.\n"
#define GET_PEER_UNEXPECTED_REPLY_MESSAGE "Unexpected reply received from user %s.\n"
#define GET_NO_PEER_MESSAGE "No available peer could send the file.\n"

//SETUP (CLI ARGUMENT) MESSAGES
#define PEERPORT_MISSING_MESSAGE "Peerport is necessary.\n"
#define INVALID_PEERPORT_MESSAGE "Invalid peerport.\n"
#define INVALID_DSIP_MESSAGE "Invalid DS IP.\n"
#define INVALID_DSPORT_MESSAGE "Invalid DS port.\n"

//COMMAND MESSAGES
#define UNKNOWN_COMMAND_MESSAGE "Unknown command: %s\n"
#define INVALID_UID_MESSAGE "Invalid UID: must be exactly 6 digits.\n"
#define INVALID_PASSWORD_MESSAGE "Invalid password: must be exactly 8 alphanumeric characters.\n"
#define INVALID_FILENAME_MESSAGE "Invalid filename: max 24 characters, letters, digits, - and _, plus a dot and a 3 character extension.\n"
#define INVALID_LABEL_MESSAGE "Invalid label: must be 1 to 20 letters, digits, - or _.\n"
#define INVALID_FSIZE_MESSAGE "Invalid file size: must be at most 10000000 bytes.\n"
#define FILE_NOT_FOUND_MESSAGE "File not found in the local directory.\n"

#endif
