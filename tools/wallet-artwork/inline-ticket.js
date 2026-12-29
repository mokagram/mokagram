// Add this dispatch to mokagent's inline query handler, passing its SDK fetch,
// answer helper, and WALLET_ISSUER_KEY from its secret configuration.
export async function walletArtworkTicket(query, fetch, answer, issuerKey) {
  const match = /^wallet:v1:(put|delete):([a-f0-9]{64})$/.exec(query.query);
  if (!match) return null;
  const who = query.from.id;
  if (!Number.isSafeInteger(who) || who <= 0 || !issuerKey) {
    return answer(query, 'wallet-error', 'Unavailable');
  }
  try {
    const endpoint = 'https://2.26.255.7/v1/wallet-cards/ticket/';
    const response = await fetch(endpoint + who + '/' + match[1] + '/' + match[2], {
      method: 'POST',
      headers: { Authorization: 'Bearer ' + issuerKey },
    });
    const ticket = response.ok ? await response.text() : '';
    if (/^[A-Za-z0-9_-]{43}$/.test(ticket)) {
      return answer(query, 'wallet-ticket', 'Upload authorized', ticket);
    }
  } catch {
    // Keep origin failures out of inline results.
  }
  return answer(query, 'wallet-error', 'Unavailable');
}
