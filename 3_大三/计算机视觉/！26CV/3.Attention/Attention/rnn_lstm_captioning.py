import math
from typing import Optional, Tuple

import torch
import torchvision
from torch import nn
from torch.nn import functional as F
from torchvision.models import feature_extraction


def hello_rnn_lstm_captioning():
    print("Hello from rnn_lstm_captioning.py!")


class ImageEncoder(nn.Module):
    """
    Convolutional network that accepts images as input and outputs their spatial
    grid features. This module servesx as the image encoder in image captioning
    model. We will use a tiny RegNet-X 400MF model that is initialized with
    ImageNet-pretrained weights from Torchvision library.

    NOTE: We could use any convolutional network architecture, but we opt for a
    tiny RegNet model so it can train decently with a single K80 GPU.
    """

    def __init__(self, pretrained: bool = True, verbose: bool = True):
        """
        Args:
            pretrained: Whether to initialize this model with pretrained weights
                from Torchvision library.
            verbose: Whether to log expected output shapes during instantiation.
        """
        super().__init__()
        self.cnn = torchvision.models.regnet_x_400mf(pretrained=pretrained)

        # Torchvision models return global average pooled features by default.
        # Our attention-based models may require spatial grid features. So we
        # wrap the ConvNet with torchvision's feature extractor. We will get
        # the spatial features right before the final classification layer.
        self.backbone = feature_extraction.create_feature_extractor(
            self.cnn, return_nodes={"trunk_output.block4": "c5"}
        )
        # We call these features "c5"

        # Pass a dummy batch of input images to infer output shape.
        dummy_out = self.backbone(torch.randn(2, 3, 224, 224))["c5"]
        self._out_channels = dummy_out.shape[1]

        if verbose:
            print("For input images in NCHW format, shape (2, 3, 224, 224)")
            print(f"Shape of output c5 features: {dummy_out.shape}")

        # Input image batches are expected to be float tensors in range [0, 1].
        # However, the backbone here expects these tensors to be normalized by
        # ImageNet color mean/std (as it was trained that way).
        # We define a function to transform the input images before extraction:
        self.normalize = torchvision.transforms.Normalize(
            mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225]
        )

    @property
    def out_channels(self):
        """
        Number of output channels in extracted image features. You may access
        this value freely to define more modules to go with this encoder.
        """
        return self._out_channels

    def forward(self, images: torch.Tensor):
        # Input images may be uint8 tensors in [0-255], change them to float
        # tensors in [0-1]. Get float type from backbone (could be float32/64).
        if images.dtype == torch.uint8:
            images = images.to(dtype=self.cnn.stem[0].weight.dtype)
            images /= 255.0

        # Normalize images by ImageNet color mean/std.
        images = self.normalize(images)

        # Extract c5 features from encoder (backbone) and return.
        # shape: (B, out_channels, H / 32, W / 32)
        features = self.backbone(images)["c5"]
        return features


class WordEmbedding(nn.Module):
    """
    Simplified version of torch.nn.Embedding.

    We operate on minibatches of size N where
    each sequence has length T. We assume a vocabulary of V words, assigning each
    word to a vector of dimension D.

    Args:
        x: Integer array of shape (N, T) giving indices of words. Each element idx
           of x muxt be in the range 0 <= idx < V.

    Returns a tuple of:
        out: Array of shape (N, T, D) giving word vectors for all input words.
    """

    def __init__(self, vocab_size: int, embed_size: int):
        super().__init__()

        # Register parameters
        self.W_embed = nn.Parameter(
            torch.randn(vocab_size, embed_size).div(math.sqrt(vocab_size))
        )

    def forward(self, x):

        out = None
        ######################################################################
        # DONE: the forward pass for word embeddings.
        ######################################################################
        
        out = self.W_embed[x]
        ######################################################################
        #                           END OF CODE                              #
        ######################################################################
        return out


def temporal_softmax_loss(x, y, ignore_index=None):
    """
    A temporal version of softmax loss for use in RNNs. We assume that we are
    making predictions over a vocabulary of size V for each timestep of a
    timeseries of length T, over a minibatch of size N. The input x gives scores
    for all vocabulary elements at all timesteps, and y gives the indices of the
    ground-truth element at each timestep. We use a cross-entropy loss at each
    timestep, *summing* the loss over all timesteps and *averaging* across the
    minibatch.

    As an additional complication, we may want to ignore the model output at some
    timesteps, since sequences of different length may have been combined into a
    minibatch and padded with NULL tokens. The optional ignore_index argument
    tells us which elements in the caption should not contribute to the loss.

    Args:
        x: Input scores, of shape (N, T, V)
        y: Ground-truth indices, of shape (N, T) where each element is in the
            range 0 <= y[i, t] < V

    Returns a tuple of:
        loss: Scalar giving loss
    """
    loss = None

    ##########################################################################
    # DONE: the temporal softmax loss function.
    #
    # REQUIREMENT: This part MUST be done in one single line of code!
    #
    # HINT: Look up the function torch.nn.functional.cross_entropy, set
    # ignore_index to the variable ignore_index (i.e., index of NULL) and
    # set reduction to either 'sum' or 'mean' (avoid using 'none' for now).
    #
    # We use a cross-entropy loss at each timestep, *summing* the loss over
    # all timesteps and *averaging* across the minibatch.
    ##########################################################################

    loss = torch.nn.functional.cross_entropy(x.reshape(-1,x.shape[2]), y.reshape(-1,), ignore_index=ignore_index, reduction='sum')/x.shape[0]
    ##########################################################################
    #                             END OF CODE                                #
    ##########################################################################

    return loss


class LSTM(nn.Module):
    """Single-layer, uni-directional LSTM module."""

    def __init__(self, input_dim: int, hidden_dim: int):
        """
        Initialize a LSTM. Model parameters to initialize:
            Wx: Weights for input-to-hidden connections, of shape (D, 4H)
            Wh: Weights for hidden-to-hidden connections, of shape (H, 4H)
            b: Biases, of shape (4H,)

        Args:
            input_dim: Input size, denoted as D before
            hidden_dim: Hidden size, denoted as H before
        """
        super().__init__()

        # Register parameters
        self.Wx = nn.Parameter(
            torch.randn(input_dim, hidden_dim * 4).div(math.sqrt(input_dim))
        )
        self.Wh = nn.Parameter(
            torch.randn(hidden_dim, hidden_dim * 4).div(math.sqrt(hidden_dim))
        )
        self.b = nn.Parameter(torch.zeros(hidden_dim * 4))

    def step_forward(
        self, x: torch.Tensor, prev_h: torch.Tensor, prev_c: torch.Tensor
    ) -> Tuple[torch.Tensor, torch.Tensor]:
        """
        Forward pass for a single timestep of an LSTM.
        The input data has dimension D, the hidden state has dimension H, and
        we use a minibatch size of N.

        Args:
            x: Input data for one time step, of shape (N, D)
            prev_h: The previous hidden state, of shape (N, H)
            prev_c: The previous cell state, of shape (N, H)
            Wx: Input-to-hidden weights, of shape (D, 4H)
            Wh: Hidden-to-hidden weights, of shape (H, 4H)
            b: Biases, of shape (4H,)

        Returns:
            Tuple[torch.Tensor, torch.Tensor]
                next_h: Next hidden state, of shape (N, H)
                next_c: Next cell state, of shape (N, H)
        """
        next_h, next_c = None, None
        ######################################################################
        # Done: the forward pass for a single timestep of an LSTM.
        ######################################################################
        
        H = prev_h.shape[1]
        a = x.mm(self.Wx) + prev_h.mm(self.Wh) + self.b
        a_i = a[:, 0*H:1*H]
        a_f = a[:, 1*H:2*H]
        a_o = a[:, 2*H:3*H]
        a_g = a[:, 3*H:4*H]
        i = torch.sigmoid(a_i)
        f = torch.sigmoid(a_f)
        o = torch.sigmoid(a_o)
        g = torch.tanh(a_g)
        next_c = f * prev_c + i * g
        next_h = o * torch.tanh(next_c)

        ######################################################################
        #                           END OF CODE                              #
        ######################################################################
        return next_h, next_c

    def forward(self, x: torch.Tensor, h0: torch.Tensor) -> torch.Tensor:
        """
        Forward pass for an LSTM over an entire sequence of data. We assume an
        input sequence composed of T vectors, each of dimension D. The LSTM
        uses a hidden size of H, and we work over a minibatch containing N
        sequences. After running the LSTM forward, we return the hidden states
        for all timesteps.

        Note that the initial cell state is passed as input, but the initial
        cell state is set to zero. Also note that the cell state is not returned;
        it is an internal variable to the LSTM and is not accessed from outside.

        Args:
            x: Input data for the entire timeseries, of shape (N, T, D)
            h0: Initial hidden state, of shape (N, H)

        Returns:
            hn: The hidden state output.
        """

        c0 = torch.zeros_like(
            h0
        )  # provide the intial cell state c0!

        hn = None
        ######################################################################
        # Done: the forward pass for an LSTM over entire timeseries
        ######################################################################

        N, T, D = x.shape
        H = h0.shape[1]

        hn = torch.zeros([N, T, H]).to(h0.device).to(h0.dtype)

        for t in range(T):
            if t == 0:
                hn[:, t, :], c = self.step_forward(x[:, t, :], h0.clone(), c0)
            else:
                hn[:, t, :], c = self.step_forward(x[:, t, :], hn[:, t - 1, :].clone(), c)

        ######################################################################
        #                           END OF CODE                              #
        ######################################################################

        return hn


class CaptioningRNN(nn.Module):
    """
    A CaptioningRNN produces captions from images using a recurrent
    neural network.

    The RNN receives input vectors of size D, has a vocab size of V, works on
    sequences of length T, has an RNN hidden dimension of H, uses word vectors
    of dimension W, and operates on minibatches of size N.

    Note that we don't use any regularization for the CaptioningRNN.

    You will implement the `__init__` method for model initialization and
    the `forward` method first, then come back for the `sample` method later.
    """

    def __init__(
        self,
        word_to_idx,
        input_dim: int = 512,
        wordvec_dim: int = 128,
        hidden_dim: int = 128,
        cell_type: str = "lstm",
        image_encoder_pretrained: bool = True,
        ignore_index: Optional[int] = None,
    ):
        """
        Construct a new CaptioningRNN instance.

        Args:
            word_to_idx: A dictionary giving the vocabulary. It contains V
                entries, and maps each string to a unique integer in the
                range [0, V).
            input_dim: Dimension D of input image feature vectors.
            wordvec_dim: Dimension W of word vectors.
            hidden_dim: Dimension H for the hidden state of the RNN.
            cell_type: What type of RNN to use; either 'rnn' or 'lstm'.
        """
        super().__init__()
        if cell_type not in {"lstm", "attn"}:
            raise ValueError('Invalid cell_type "%s"' % cell_type)

        self.cell_type = cell_type
        self.word_to_idx = word_to_idx
        self.idx_to_word = {i: w for w, i in word_to_idx.items()}

        vocab_size = len(word_to_idx)

        self._null = word_to_idx["<NULL>"]
        self._start = word_to_idx.get("<START>", None)
        self._end = word_to_idx.get("<END>", None)
        self.ignore_index = ignore_index

        ######################################################################
        # TODO: Initialize the image captioning module. Refer to the TODO
        # in the self.forward function on layers you need to create.
        #
        # You may want to check the following pre-defined classes:
        # ImageEncoder, WordEmbedding, LSTM, AttentionLSTM, nn.Linear
        #
        # (1) output projection (from LSTM hidden state to vocab probability)
        # (2) feature projection (from CNN pooled feature to h0)
        ######################################################################
        # Replace "pass" statement with your code
        self.encoder = ImageEncoder(pretrained=image_encoder_pretrained, verbose=False)
        self.embed = WordEmbedding(vocab_size, wordvec_dim)
        
        if self.cell_type == "lstm":
            self.rnn = LSTM(wordvec_dim, hidden_dim)
        elif self.cell_type == "attn":
            self.rnn = AttentionLSTM(wordvec_dim, hidden_dim)
            
        self.feature_proj = nn.Linear(input_dim, hidden_dim)
        self.vocab_proj = nn.Linear(hidden_dim, vocab_size)
        
        ######################################################################
        #                            END OF YOUR CODE                        #
        ######################################################################

    def forward(self, images, captions):
        """
        Compute training-time loss for the RNN. We input images and the GT
        captions for those images, and use an RNN (or LSTM) to compute loss. The
        backward part will be done by torch.autograd.

        Args:
            images: Input images, of shape (N, 3, 112, 112)
            captions: Ground-truth captions; an integer array of shape (N, T + 1)
                where each element is in the range 0 <= y[i, t] < V

        Returns:
            loss: A scalar loss
        """
        # Cut captions into two pieces: captions_in has everything but the last
        # word and will be input to the RNN; captions_out has everything but the
        # first word and this is what we will expect the RNN to generate. These
        # are offset by one relative to each other because the RNN should produce
        # word (t+1) after receiving word t. The first element of captions_in
        # will be the START token, and the first element of captions_out will
        # be the first word.
        captions_in = captions[:, :-1]
        captions_out = captions[:, 1:]

        loss = 0.0
        ######################################################################
        # TODO: Implement the forward pass for the CaptioningRNN.
        # In the forward pass you will need to do the following:
        # (1) Use an affine transformation layer to project the image feature to
        #     the initial hidden state $h0$ (for LSTM, of shape (N, H) ) 
        #     or the projected CNN activation input $A$ (for Attention LSTM,
        #     of shape (N, H, 4, 4)).
        #     PS:
        #       for LSTM, images --featureExtractor--> feature [N,outchannel,4,4] 
        #                   -> pooling-feature, e.g. poolingfeature = feature.mean(dim=(2, 3)) [N,outchannel]
        #                   --affinelayer--> h0 [N, H]
        #       for Attn, images --featureExtractor--> feature [N,outchannel,4,4]
        #                   --permute--> [N,4,4,outchannel]
        #                   --affinelayer--> [N,4,4,H] --permute--> A [N,H,4,4]
        # (2) Use a word embedding layer to transform the words in captions_in
        #     from indices to vectors, giving an array of shape (N, T, W).
        # (3) Use either a vanilla LSTM (depending on self.cell_type) to
        #     process the sequence of input word vectors and produce hidden state
        #     vectors for all timesteps, producing an array of shape (N, T, H).
        # (4) Use a (temporal) affine transformation to compute scores over the
        #     vocabulary at every timestep using the hidden states, giving an
        #     array of shape (N, T, V).
        # (5) Use (temporal) softmax to compute loss using captions_out, ignoring
        #     the points where the output word is <NULL>.
        #
        # Do not worry about regularizing the weights or their gradients!
        ######################################################################
        # Replace "pass" statement with your code
        features = self.encoder(images) # Shape: (N, out_channels, 4, 4)
        
        if self.cell_type == "lstm":
            # Pool features: (N, out_channels, 4, 4) -> (N, out_channels)
            pooled_features = features.mean(dim=(2, 3))
            h0 = self.feature_proj(pooled_features)
            
            # (2 & 3) Embed words and run standard LSTM
            embeds = self.embed(captions_in)
            hn = self.rnn(embeds, h0)
            
        elif self.cell_type == "attn":
            # Permute: (N, out_channels, 4, 4) -> (N, 4, 4, out_channels)
            features_permuted = features.permute(0, 2, 3, 1)
            # Project and permute back: (N, 4, 4, H) -> (N, H, 4, 4)
            A = self.feature_proj(features_permuted).permute(0, 3, 1, 2)
            
            # (2 & 3) Embed words and run Attention LSTM
            embeds = self.embed(captions_in)
            hn = self.rnn(embeds, A)

        # (4) Compute vocabulary scores
        scores = self.vocab_proj(hn)
        
        # (5) Compute Loss
        loss = temporal_softmax_loss(scores, captions_out, ignore_index=self.ignore_index)

        ######################################################################
        #                           END OF YOUR CODE                         #
        ######################################################################

        return loss

    def sample(self, images, max_length=15):
        """
        Run a test-time forward pass for the model, sampling captions for input
        feature vectors.

        At each timestep, we embed the current word, pass it and the previous hidden
        state to the RNN to get the next hidden state, use the hidden state to get
        scores for all vocab words, and choose the word with the highest score as
        the next word. The initial hidden state is computed by applying an affine
        transform to the image features, and the initial word is the <START>
        token.

        For LSTMs you will also have to keep track of the cell state; in that case
        the initial cell state should be zero.

        Args:
            images: Input images, of shape (N, 3, 112, 112)
            max_length: Maximum length T of generated captions

        Returns:
            captions: Array of shape (N, max_length) giving sampled captions,
                where each element is an integer in the range [0, V). The first
                element of captions should be the first sampled word, not the
                <START> token.
        """
        N = images.shape[0]
        captions = self._null * images.new(N, max_length).fill_(1).long()

        if self.cell_type == "attn":
            attn_weights_all = images.new(N, max_length, 4, 4).fill_(0).float()

        ######################################################################
        # TODO: Implement test-time sampling for the model. You will need to
        # initialize the hidden state of the RNN by applying the learned affine
        # transform to the image features. The first word that you feed to
        # the RNN should be the <START> token; its value is stored in the
        # variable self._start. At each timestep you will need to do to:
        # (1) Embed the previous word using the learned word embeddings
        # (2) Make an RNN step using the previous hidden state and the embedded
        #     current word to get the next hidden state.
        # (3) Apply the learned affine transformation to the next hidden state to
        #     get scores for all words in the vocabulary
        # (4) Select the word with the highest score as the next word, writing it
        #     (the word index) to the appropriate slot in the captions variable
        #
        # For simplicity, you do not need to stop generating after an <END> token
        # is sampled, but you can if you want to.
        #
        # NOTE: we are still working over minibatches in this function. Also if
        # you are using an LSTM, initialize the first cell state to zeros.
        # For AttentionLSTM, first project the 1280x4x4 CNN feature activation
        # to $A$ of shape Hx4x4. The LSTM initial hidden state and cell state
        # would both be A.mean(dim=(2, 3)).
        #######################################################################
        # Replace "pass" statement with your code
        features = self.encoder(images)
        
        # Initialize hidden state and cell state based on cell type
        if self.cell_type == "lstm":
            h = self.feature_proj(features.mean(dim=(2, 3)))
            c = torch.zeros_like(h)
        elif self.cell_type == "attn":
            A = self.feature_proj(features.permute(0, 2, 3, 1)).permute(0, 3, 1, 2)
            h = A.mean(dim=(2, 3))
            c = h.clone()

        # Start with the <START> token
        word = torch.full((N,), self._start, dtype=torch.long, device=images.device)

        for t in range(max_length):
            # (1) Embed the previous word (add time dim, embed, then remove time dim)
            embed = self.embed(word.unsqueeze(1)).squeeze(1)
            
            # (2) Make an RNN step
            if self.cell_type == "lstm":
                h, c = self.rnn.step_forward(embed, h, c)
            elif self.cell_type == "attn":
                attn_emb, attn_weights = dot_product_attention(h, A)
                attn_weights_all[:, t, :, :] = attn_weights
                h, c = self.rnn.step_forward(embed, h, c, attn_emb)

            # (3) Apply affine transformation to get scores
            scores = self.vocab_proj(h)
            
            # (4) Select word with highest score
            word = scores.argmax(dim=1)
            captions[:, t] = word

        ######################################################################
        #                           END OF YOUR CODE                         #
        ######################################################################
        if self.cell_type == "attn":
            return captions, attn_weights_all.cpu()
        else:
            return captions



def dot_product_attention(prev_h, A):
    """
    A simple scaled dot-product attention layer.

    Args:
        prev_h: The LSTM hidden state from previous time step, of shape (N, H)
        A: **Projected** CNN feature activation, of shape (N, H, 4, 4),
         where H is the LSTM hidden state size

    Returns:
        attn: Attention embedding output, of shape (N, H)
        attn_weights: Attention weights, of shape (N, 4, 4)

    """
    N, H, D_a, _ = A.shape

    attn, attn_weights = None, None
    ##########################################################################
    # TODO: Implement the scaled dot-product attention we described earlier. 
    # You will use this function for `AttentionLSTM` forward and sample      
    # functions. HINT: Make sure you reshape attn_weights back to (N, 4, 4)! 
    # Steps:
    #   1. Flat A by view(): (N, H, 4, 4) -> (N, H, 16)
    #   2. compute scores by bmm(): (N, 1, H) * (N, H, 16) -> (N, 1, 16) -> (N,16)
    #   3. scale scores by div sqrt(H)
    #   4. get attn_weights (N,16) by softmax
    #   5. cal attn by bmm(A, atten): (N, H, 16) * (N, 16, 1) -> (N, H, 1) -> (N, H)
    ##########################################################################
    # Replace "pass" statement with your code
    # 1. Flatten A: (N, H, 4, 4) -> (N, H, 16)
    A_flat = A.view(N, H, -1)
    
    # 2. Compute scores by bmm(): (N, 1, H) * (N, H, 16) -> (N, 1, 16) -> (N, 16)
    scores = torch.bmm(prev_h.unsqueeze(1), A_flat).squeeze(1)
    
    # 3. Scale scores
    scores = scores / math.sqrt(H)
    
    # 4. Get attn_weights (N, 16) by softmax
    attn_weights_flat = F.softmax(scores, dim=1)
    
    # 5. Calculate attention context by bmm(A, attn): (N, H, 16) * (N, 16, 1) -> (N, H, 1) -> (N, H)
    attn = torch.bmm(A_flat, attn_weights_flat.unsqueeze(2)).squeeze(2)
    
    # Reshape weights back for visualization
    attn_weights = attn_weights_flat.view(N, D_a, D_a)
    
    ##########################################################################
    #                             END OF YOUR CODE                           #
    ##########################################################################

    return attn, attn_weights


class AttentionLSTM(nn.Module):
    """
    This is our single-layer, uni-directional Attention module.

    Args:
        input_dim: Input size, denoted as D before
        hidden_dim: Hidden size, denoted as H before
    """

    def __init__(self, input_dim: int, hidden_dim: int):
        """
        Initialize a LSTM. Model parameters to initialize:
            Wx: Weights for input-to-hidden connections, of shape (D, 4H)
            Wh: Weights for hidden-to-hidden connections, of shape (H, 4H)
            Wattn: Weights for attention-to-hidden connections, of shape (H, 4H)
            b: Biases, of shape (4H,)
        """
        super().__init__()

        # Register parameters
        self.Wx = nn.Parameter(
            torch.randn(input_dim, hidden_dim * 4).div(math.sqrt(input_dim))
        )
        self.Wh = nn.Parameter(
            torch.randn(hidden_dim, hidden_dim * 4).div(math.sqrt(hidden_dim))
        )
        self.Wattn = nn.Parameter(
            torch.randn(hidden_dim, hidden_dim * 4).div(math.sqrt(hidden_dim))
        )
        self.b = nn.Parameter(torch.zeros(hidden_dim * 4))

    def step_forward(
        self,
        x: torch.Tensor,
        prev_h: torch.Tensor,
        prev_c: torch.Tensor,
        attn: torch.Tensor,
    ) -> Tuple[torch.Tensor, torch.Tensor]:
        """
        Args:
            x: Input data for one time step, of shape (N, D)
            prev_h: The previous hidden state, of shape (N, H)
            prev_c: The previous cell state, of shape (N, H)
            attn: The attention embedding, of shape (N, H)

        Returns:
            next_h: The next hidden state, of shape (N, H)
            next_c: The next cell state, of shape (N, H)
        """

        #######################################################################
        # TODO: Implement forward pass for a single timestep of attention LSTM.
        # Feel free to re-use all of the codes from `LSTM.step_forward()`.
        # HINT: You need to modify ONLY one line of reused codes.
        #######################################################################
        next_h, next_c = None, None
        # Replace "pass" statement with your code
        H = prev_h.shape[1]
        
        # This is the single modified line accommodating `attn.mm(self.Wattn)`
        a = x.mm(self.Wx) + prev_h.mm(self.Wh) + attn.mm(self.Wattn) + self.b
        
        a_i = a[:, 0*H:1*H]
        a_f = a[:, 1*H:2*H]
        a_o = a[:, 2*H:3*H]
        a_g = a[:, 3*H:4*H]
        
        i = torch.sigmoid(a_i)
        f = torch.sigmoid(a_f)
        o = torch.sigmoid(a_o)
        g = torch.tanh(a_g)
        
        next_c = f * prev_c + i * g
        next_h = o * torch.tanh(next_c)
        
        ######################################################################
        #                           END OF YOUR CODE                         #
        ######################################################################
        return next_h, next_c

    def forward(self, x: torch.Tensor, A: torch.Tensor):
        """
        Forward pass for an LSTM over an entire sequence of data. We assume an
        input sequence composed of T vectors, each of dimension D. The LSTM uses
        a hidden size of H, and we work over a minibatch containing N sequences.
        After running the LSTM forward, we return hidden states for all timesteps.

        Note that the initial cell state is passed as input, but the initial cell
        state is set to zero. Also note that the cell state is not returned; it
        is an internal variable to the LSTM and is not accessed from outside.

        h0 and c0 are same initialized as the global image feature (meanpooled A)
        For simplicity, we implement scaled dot-product attention, which means in
        Eq. 4 of the paper (https://arxiv.org/pdf/1502.03044.pdf),
        f_{att}(a_i, h_{t-1}) equals to the scaled dot product of a_i and h_{t-1}.

        Args:
            x: Input data for the entire timeseries, of shape (N, T, D)
            A: The projected CNN feature activation, of shape (N, H, 4, 4)

        Returns:
            hn: The hidden state output
        """

        # The initial hidden state h0 and cell state c0 are initialized
        # differently in AttentionLSTM from the original LSTM and hence
        # we provided them for you.
        h0 = A.mean(dim=(2, 3))  # Initial hidden state, of shape (N, H)
        c0 = h0  # Initial cell state, of shape (N, H)

        ######################################################################
        # TODO: Implement the forward pass for an LSTM over an entire time-  #
        # series. You should use the `dot_product_attention` function that   #
        # is defined outside this module.                                    #
        # Feel free to re-use all of the codes from `LSTM.forward()`.        #
        # Try .clone() for all hidden state variable if you come across      #
        # errors.                                                            #
        ######################################################################
        hn = None
        # Replace "pass" statement with your code
        N, T, D = x.shape
        H = h0.shape[1]
        hn = torch.zeros([N, T, H], device=h0.device, dtype=h0.dtype)
        
        # Clone heavily to prevent inplace autograd graph modification errors
        h, c = h0.clone(), c0.clone()
        
        for t in range(T):
            attn_emb, _ = dot_product_attention(h, A)
            h, c = self.step_forward(x[:, t, :], h, c, attn_emb)
            hn[:, t, :] = h

        ######################################################################
        #                           END OF YOUR CODE                         #
        ######################################################################
        return hn
