# Ejecutar con Source desde RStudio, directorio de trabajo = raiz PT-F3-F1.
# Oraculos independientes: refit desde TODAS las filas, no desde CSV C.
base32 <- Sys.getenv("VMAR_R32_PROJECT_DIR", unset = "")
base128 <- Sys.getenv("VMAR_R128_PROJECT_DIR", unset = "")
if (!dir.exists(base32) || !dir.exists(base128))
  stop("Configure VMAR_R32_PROJECT_DIR y VMAR_R128_PROJECT_DIR con las carpetas R originales.")
env32 <- new.env(parent = globalenv())
env128 <- new.env(parent = globalenv())
source(file.path(base32,"R","06_modelo_centroides_img3232.R"),local=env32)
source(file.path(base128,"R","05_modelo_centroides_img128128.R"),local=env128)
stopifnot(is.function(env32$.score_centroides),is.function(env32$.softmax_img3232),
          is.function(env128$.score_centroides_img128128),is.function(env128$.softmax_img128128))
cat("PT-F3-F1 funciones originales R32/R128 cargadas PASS\n")

train <- matrix(c(1,1,3,1,6,5,8,5),ncol=2,byrow=TRUE)
y <- c("11","11","22","22")
batch1 <- matrix(c(2,2,9,5),ncol=2,byrow=TRUE)
batch2 <- matrix(c(4,0,7,7),ncol=2,byrow=TRUE)
yb <- c("11","22")
queries <- matrix(c(2.5,1.5,4.5,3,7,6),ncol=2,byrow=TRUE)
classes <- c("11","22")
stopifnot(length(unique(c(101L,102L,201L,202L,601L,602L,603L,604L)))==8L)

make_oracle <- function(name,score_function,softmax_function,output_path) {
  X <- train; labels <- y
  steps <- vector("list",3)
  for (step in 0:2) {
    if(step==1L){X <- rbind(X,batch1);labels <- c(labels,yb)}
    if(step==2L){X <- rbind(X,batch2);labels <- c(labels,yb)}
    centroids <- do.call(rbind,lapply(classes,function(k)
      colMeans(X[labels==k,,drop=FALSE])))
    rownames(centroids) <- classes
    counts <- vapply(classes,function(k)sum(labels==k),integer(1))
    S <- score_function(queries,centroids)
    P <- softmax_function(S)
    D <- -S
    winner <- apply(D,1,function(row)which.min(row))
    ties <- apply(D,1,function(row)as.integer(sum(row==min(row))>1L))
    rows <- vector("list",6)
    n <- 0L
    for(i in seq_len(3L)) for(k in seq_len(2L)) {
      n <- n+1L
      rows[[n]] <- data.frame(
        step=step,class_id=as.integer(classes[k]),n=counts[k],
        mu_1=centroids[k,1],mu_2=centroids[k,2],query_id=i,
        distance=D[i,k],score=S[i,k],normalized_score=P[i,k],
        predicted_class_id=as.integer(classes[winner[i]]),tie=ties[i],
        revision=step,calibration_state=if(step==0L)0L else 1L,
        row.names=NULL)
    }
    steps[[step+1L]] <- do.call(rbind,rows)
  }
  result <- do.call(rbind,steps)
  dir.create(dirname(output_path),recursive=TRUE,showWarnings=FALSE)
  old <- getOption("digits");options(digits=17)
  on.exit(options(digits=old),add=TRUE)
  write.table(result,output_path,sep=",",quote=FALSE,row.names=FALSE,col.names=TRUE)
  cat(sprintf("PT-F3-F1 independent %s refit oracle PASS: rows=%d steps=3 file=%s\n",
              name,nrow(result),output_path))
  print(result)
  invisible(result)
}

resultado32 <- make_oracle("R32",env32$.score_centroides,env32$.softmax_img3232,
                           "evidence/PT_F3_F1/pt_f3_r32.csv")
resultado128 <- make_oracle("R128",env128$.score_centroides_img128128,
                            env128$.softmax_img128128,
                            "evidence/PT_F3_F1/pt_f3_r128.csv")
cat("PT-F3-F1 independent R32/R128 refit oracle PASS\n")
