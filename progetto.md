
# Descrizione

Processi usano l'indirizzo 127.0.0.1 (local host).

Tipi di entita' del sistema:
1. `Coordinator`:
    - mantiene l'elenco degli `Storage` attivi, e l'indice dei file memorizzati nel Storage
    - Non trasferisce il contenuto del file
    - le directory dei vari Storage devono essere distinte (..?)

2. `Storage`
    - memorizza fisicamente i file in una directory locale
    - Si registra presso il `Coordinator`
    - accetta connessioni TCP dai Client per upload e download
        -> mi immagino scrittura con una send() e recv()
3. `Client`
    - Richiede al `Coordinator` dove memorizzare o trovare un file
    - trasferisce il contenuto *direttamente* con lo `Storage` indicato

Il Client fa uno scambio di dati tramite il protocollo TCP con il Coordinator *prima* di fare un trasferimento allo Storage.
Lo Storage mantiene una connessione TCP persistente con il Coordinator.

Tutto deve essere comunicato tramite socket, non si possono usare file condivisi, memoria condivisa, etc.

---

# Esecuzione

Devo creare un MakeFile che crea produce tre eseguibili:
- `coordinator`, `storage`, e `client`

La porta del coordinator viene fornito alla chiamata `./coordinator <coordinator_port>`.
- I think I need to setup the storage and client ports given that we're using TCP and it's not established by the execution of the executables

Si puo' scrivere quello che ci pare per il testo di debug.

For error handling the following case needs to be covered:
- Se all'avvio un parametro non e' valido, oppure se lo Storage non riesce a registrarsi presso il Coordinator, 
    => stampa messaggio di errore con exit status diverso da 0


--- 

# Convenzioni del protocollo applicativo

Il contenuto deve essere trattato come una sequenza generica di byte. non si puo' interpretare il contenuto riga per riga per determinare la fine del file (?)

Dimensione compresa tra `[0, 10MB]`.

La dimensione del file deve essere ricavata programmaticamente
- si puo' usare stat() o fstat()

Il file deve essere trasferito in streaming, non si puo' allocare un buffer grande quanto l'intero file (?). In ogni iterazione di lettura/scrittura, devono essere gestiti al massimo 4096 Byte.

Per identificare file all'interno del sistema, il nome del file, `remote_name` deve rispettare l'espressione:
`[A-Za-z0-9._-]+`
Con lunghezza massima da `[1, 64]` caratteri. There's more reservations to structure of remote_name, but I won't get into that.

I vincoli sul `remote_name` devono essere controllati sia dal Client, prima di contattare il Coordinator, sia dal Coordinator e dallo Storage, che non devono fidarsi dei messaggi ricevuti.


There's a paragraph and table on control message formatting, it'll probably come up later.


--- 

# Protocolli

Come descritto sopra, ci saranno tre divere connessioni TCP:
1. Storage <-> Coordinator
2. Client <-> Coordinator
3. Client <-> Storage


## 1. `Storage <-> Coordinator`

Given that the client goes through the Coordinator before having interactions with the Storage, when the storage is setup, it communicates with the Coordinator.

### Avvio

All'avvio (i think of the whole system? maybe we setup a fixed number of storages) ogni Storage deve fare le seguenti cose:
1. verificare che `storage_directory` esista e sia una directory
    - se non esiste, termina con errore

2. Crea il listening socket sulla `storage_port`
    - decided by....

3. apre una connessione TCP persistente verso il Coordinator. Invia REGISTER, e attende REGISTERED

4. dopo la registrazione, inizia ad accettare connessioni dai Client.


Test useranno sempre directory vuote; lo Storage puo' eliminare eventuali file .part gia' esistenti.


### Registrazione dello Storage

Storage invia al Coordinator il suo `storage_port`

Coordinator risponde con il `storage_id`. 
- storage_id e' un intero positivo assegnato dal Coordinator in ordine crescente a partire da 1 per ogni registrazione valida

Il Coordinator riceve sulla stessa porta connessioni da Client e Storage
- li distingue dal primo messaggio (credo che questo sia il messaggio di controllo)
1. Connessione che inizia con REGISTER:
    - connessione persistente dello `Storage`
2. Connessione che inizia con: {PUT, GET, o LIST}:
    - connessione Client

Ci sono degli errori da gestire notati nel file


### Notifica di memorizzazione completata

I'm assuming this comes after a Client has sent bytes

The Storage then has to send to the Coordinator a STORED message with <remote_name> and <size> (file name and file size)

There's also an error to be handled noted in the pdf


## 2. Protocollo Client <-> Coordinator


