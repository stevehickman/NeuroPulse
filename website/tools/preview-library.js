// Only in a --preview build, for a host that refuses .npps files: answers the simulator's requests for them from one JSON file.
{
  const real = window.fetch.bind(window);
  let library;
  window.fetch = async (url, options) => {
    const name = String(url?.url ?? url).match(/protocols\/predefined\/([^/?]+\.npps)$/)?.[1];
    if (!name) return real(url, options);
    library ??= real('../protocols/predefined/library.json').then(r => r.json());
    const text = (await library)[name];
    return text === undefined ? new Response('', { status: 404 }) : new Response(text);
  };
}
