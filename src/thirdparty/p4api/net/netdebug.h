/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * -vnet=1 show listen/connect/disconnect 
 * -vnet=4 show send/receive buffer contents
 * -vnet=5 show details of transport operations
 */

# define DEBUG_CONNECT	( p4debug.GetLevel( DT_NET ) >= 1 )
# define DEBUG_BUFFER	( p4debug.GetLevel( DT_NET ) >= 4 )
# define DEBUG_TRANS	( p4debug.GetLevel( DT_NET ) >= 5 )
